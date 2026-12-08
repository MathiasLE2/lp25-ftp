/**
 * @file serveur.c
 * @brief Boucle d'écoute, authentification et traitement des requêtes (mode un client à la fois).
 */
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "commun/protocole.h"
#include "reseau/reseau.h"
#include "serveur/serveur.h"
#include "transfert/transfert.h"

/**
 * @brief Copie le chemin reçu dans une chaîne C terminée par '\0'.
 * @param donnees chemin reçu (pas de '\0', NULL si vide)
 * @param len longueur reçue
 * @param relatif tampon de sortie de LONGUEUR_CHEMIN_MAX octets
 * @return 0 si la copie a réussi, -1 si le chemin est trop long
 */
static int copier_chemin(const void *donnees, uint32_t len, char *relatif) {
    if (len >= LONGUEUR_CHEMIN_MAX) {
        return -1;
    }
    if (len > 0) {
        memcpy(relatif, donnees, len);
    }
    relatif[len] = '\0';
    return 0;
}

/**
 * @brief Transforme le chemin reçu en chemin absolu existant dans la racine.
 *
 * Envoie lui-même le MSG_ERREUR au client en cas de problème.
 *
 * @return 0 si absolu contient un chemin valide, 1 si une erreur a été envoyée,
 *         -1 si la connexion a échoué
 */
static int chemin_existant(int fd, const config_serveur *cfg, const void *donnees, uint32_t len,
                           char *absolu) {
    char relatif[LONGUEUR_CHEMIN_MAX];
    if (copier_chemin(donnees, len, relatif) != 0 ||
        fichiers_resoudre_chemin(cfg->racine, relatif, absolu, PATH_MAX) != 0) {
        return reseau_envoyer_erreur(fd, ERR_CHEMIN_INVALIDE, "chemin invalide") == 0 ? 1 : -1;
    }
    // fichiers_resoudre_chemin accepte un fichier pas encore créé : ici il doit exister
    struct stat infos;
    if (lstat(absolu, &infos) != 0) {
        return reseau_envoyer_erreur(fd, ERR_INTROUVABLE, "introuvable") == 0 ? 1 : -1;
    }
    return 0;
}

/**
 * @brief Répond à MSG_LISTER.
 * @return 0 si la réponse est envoyée, -1 si la connexion a échoué
 */
static int traiter_lister(int fd, const config_serveur *cfg, const void *donnees, uint32_t len) {
    char absolu[PATH_MAX];
    int etat = chemin_existant(fd, cfg, donnees, len, absolu);
    if (etat != 0) {
        return etat < 0 ? -1 : 0;
    }
    struct stat infos;
    if (stat(absolu, &infos) != 0 || !S_ISDIR(infos.st_mode)) {
        return reseau_envoyer_erreur(fd, ERR_CHEMIN_INVALIDE, "pas un dossier");
    }
    return fichiers_lister(fd, absolu);
}

/**
 * @brief Répond à MSG_TELECHARGER en envoyant le fichier ou dossier demandé.
 * @return 0 si la réponse est envoyée, -1 si la connexion a échoué
 */
static int traiter_telecharger(int fd, const config_serveur *cfg, const void *donnees,
                               uint32_t len) {
    char absolu[PATH_MAX];
    int etat = chemin_existant(fd, cfg, donnees, len, absolu);
    if (etat != 0) {
        return etat < 0 ? -1 : 0;
    }
    if (transfert_envoyer_chemin(fd, absolu, false, NULL, NULL) != 0) {
        // l'envoi a pu s'arrêter au milieu : le client recevra cette erreur à la place de la suite
        return reseau_envoyer_erreur(fd, ERR_ENTREE_SORTIE, "erreur pendant l'envoi");
    }
    return 0;
}

/**
 * @brief Répond à MSG_SUPPRIMER.
 * @return 0 si la réponse est envoyée, -1 si la connexion a échoué
 */
static int traiter_supprimer(int fd, const config_serveur *cfg, const void *donnees, uint32_t len) {
    char absolu[PATH_MAX];
    int etat = chemin_existant(fd, cfg, donnees, len, absolu);
    if (etat != 0) {
        return etat < 0 ? -1 : 0;
    }
    // "" ou "." donne la racine : on ne la supprime jamais
    if (strcmp(absolu, cfg->racine) == 0) {
        return reseau_envoyer_erreur(fd, ERR_PERMISSION, "impossible de supprimer la racine");
    }
    if (fichiers_supprimer_recursif(absolu) != 0) {
        return reseau_envoyer_erreur(fd, ERR_PERMISSION, "suppression refusée");
    }
    return reseau_envoyer_message(fd, MSG_OK, 0, NULL, 0);
}

/**
 * @brief Reçoit un envoi du client (il commence directement par MSG_ELEMENT).
 * @return 0 si la réponse est envoyée, -1 si la connexion a échoué
 */
static int traiter_envoi(int fd, const config_serveur *cfg) {
    if (transfert_recevoir_chemin(fd, cfg->racine, NULL, NULL) == 0) {
        return reseau_envoyer_message(fd, MSG_OK, 0, NULL, 0);
    }

    // réception arrêtée au milieu : on jette la suite de l'envoi jusqu'à
    // MSG_FIN_TRANSFERT, sinon on lirait des blocs comme de nouvelles demandes
    entete_message entete;
    void *donnees = NULL;
    while (reseau_recevoir_message(fd, &entete, &donnees) == 0) {
        free(donnees);
        if (entete.type == MSG_FIN_TRANSFERT) {
            return reseau_envoyer_erreur(fd, ERR_ENTREE_SORTIE, "envoi refusé");
        }
    }
    return -1;
}

/**
 * @brief Regarde le type du prochain message sans le retirer de la socket.
 *
 * Nécessaire pour l'envoi : transfert_recevoir_chemin veut lire elle-même le
 * premier MSG_ELEMENT. MSG_PEEK lit l'octet sans le consommer (le type est le
 * premier octet de l'en-tête).
 *
 * @return le type du message, ou -1 si le client s'est déconnecté
 */
static int type_suivant(int fd) {
    uint8_t type;
    ssize_t n;
    do {
        n = recv(fd, &type, 1, MSG_PEEK);
    } while (n < 0 && errno == EINTR);
    return n == 1 ? (int)type : -1;
}

/**
 * @brief Vérifie le premier message du client, qui doit être MSG_AUTH.
 * @return 0 si le client est authentifié, -1 sinon
 */
static int authentifier(int fd, const config_serveur *cfg) {
    entete_message entete;
    void *donnees = NULL;
    if (reseau_recevoir_message(fd, &entete, &donnees) != 0) {
        return -1;
    }

    int resultat = 0;
    if (entete.type != MSG_AUTH) {
        reseau_envoyer_erreur(fd, ERR_PROTOCOLE, "authentification attendue");
        resultat = -1;
    } else if (serveur_verifier_mot_de_passe(cfg, donnees != NULL ? donnees : "",
                                             entete.longueur) != 0) {
        reseau_envoyer_erreur(fd, ERR_AUTH, "mot de passe incorrect");
        resultat = -1;
    } else if (reseau_envoyer_message(fd, MSG_OK, 0, NULL, 0) != 0) {
        resultat = -1;
    }
    free(donnees);
    return resultat;
}

/**
 * @brief Traite toutes les demandes d'un client jusqu'à MSG_FIN_SESSION ou déconnexion.
 * @param fd connexion avec le client
 * @param cfg configuration du serveur
 * @return 0 si la session s'est terminée normalement, -1 sinon
 */
int serveur_traiter_client(int fd, const config_serveur *cfg) {
    if (fd < 0 || cfg == NULL) {
        return -1;
    }
    if (authentifier(fd, cfg) != 0) {
        printf("Client refusé (authentification)\n");
        return -1;
    }
    printf("Client authentifié\n");

    for (;;) {
        int type = type_suivant(fd);
        if (type < 0) {
            return -1; // client déconnecté sans MSG_FIN_SESSION
        }
        if (type == MSG_ELEMENT) {
            if (traiter_envoi(fd, cfg) != 0) {
                return -1;
            }
            continue;
        }

        entete_message entete;
        void *donnees = NULL;
        if (reseau_recevoir_message(fd, &entete, &donnees) != 0) {
            return -1;
        }

        int etat = 0;
        switch (entete.type) {
        case MSG_LISTER:
            etat = traiter_lister(fd, cfg, donnees, entete.longueur);
            break;
        case MSG_TELECHARGER:
            etat = traiter_telecharger(fd, cfg, donnees, entete.longueur);
            break;
        case MSG_SUPPRIMER:
            etat = traiter_supprimer(fd, cfg, donnees, entete.longueur);
            break;
        case MSG_FIN_SESSION:
            free(donnees);
            return 0;
        default:
            etat = reseau_envoyer_erreur(fd, ERR_PROTOCOLE, "demande inconnue");
            break;
        }
        free(donnees);
        if (etat != 0) {
            return -1;
        }
    }
}

/**
 * @brief Ouvre le port puis sert les clients un par un, sans fin.
 * @param cfg configuration du serveur
 * @return -1 si le port n'a pas pu être ouvert (sinon ne se termine pas)
 */
int serveur_lancer(const config_serveur *cfg) {
    if (cfg == NULL) {
        return -1;
    }
    // sans ça, écrire vers un client déjà parti tuerait tout le serveur (signal SIGPIPE)
    signal(SIGPIPE, SIG_IGN);

    if (cfg->multi) {
        printf("Mode -m pas encore disponible : un client à la fois\n");
    }

    int fd_ecoute = reseau_ecouter(cfg->port, 5);
    if (fd_ecoute < 0) {
        perror("ouverture du port");
        return -1;
    }
    printf("Serveur en écoute sur le port %u, racine %s\n", (unsigned)cfg->port, cfg->racine);

    for (;;) {
        int fd = reseau_accepter(fd_ecoute);
        if (fd < 0) {
            perror("accept");
            continue;
        }
        printf("Client connecté\n");
        serveur_traiter_client(fd, cfg);
        close(fd);
        printf("Client déconnecté\n");
    }
}

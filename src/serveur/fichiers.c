/**
 * @file fichiers.c
 * @brief Opérations sur les fichiers du serveur.
 */
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "commun/protocole.h"
#include "reseau/reseau.h"
#include "serveur/serveur.h"

/**
 * @brief Teste si chemin est dans racine.
 * @param racine chemin absolu de la racine
 * @param chemin chemin absolu à tester
 * @return 1 si chemin est dans racine, 0 sinon
 */
static int est_dans_racine(const char *racine, const char *chemin) {
    size_t n = strlen(racine);
    if (strncmp(chemin, racine, n) != 0) {
        return 0;
    }
    if (n == 1) {
        return 1; // racine = "/"
    }
    // "/srv/partage2" commence par "/srv/partage" mais n'est pas dedans
    return chemin[n] == '\0' || chemin[n] == '/';
}

/**
 * @brief Construit le chemin absolu d'un élément demandé par le client.
 *
 * Refuse tout chemin qui sort de la racine (avec "../" ou un lien symbolique).
 * L'élément peut ne pas encore exister (envoi d'un nouveau fichier).
 *
 * @param racine chemin absolu de la racine
 * @param relatif chemin envoyé par le client ("" pour la racine)
 * @param sortie tampon qui reçoit le chemin absolu
 * @param taille_sortie taille de sortie
 * @return 0 si le chemin est valide, -1 sinon
 */
int fichiers_resoudre_chemin(const char *racine, const char *relatif, char *sortie,
                             size_t taille_sortie) {
    if (racine == NULL || relatif == NULL || sortie == NULL) {
        return -1;
    }

    char candidat[PATH_MAX];
    int n = snprintf(candidat, sizeof(candidat), "%s/%s", racine, relatif);
    if (n < 0 || (size_t)n >= sizeof(candidat)) {
        return -1; // chemin trop long
    }

    char resolu[PATH_MAX];
    if (realpath(candidat, resolu) == NULL) {
        if (errno != ENOENT) {
            return -1;
        }
        // le fichier n'existe pas encore : on résout son dossier parent
        char *slash = strrchr(candidat, '/');
        char *nom = slash + 1;
        if (strcmp(nom, "") == 0 || strcmp(nom, ".") == 0 || strcmp(nom, "..") == 0) {
            return -1;
        }
        *slash = '\0';

        char parent[PATH_MAX];
        if (realpath(candidat, parent) == NULL) {
            return -1;
        }
        n = snprintf(resolu, sizeof(resolu), "%s/%s", parent, nom);
        if (n < 0 || (size_t)n >= sizeof(resolu)) {
            return -1;
        }
        // si quelque chose existe quand même, c'est un lien cassé : on refuse
        struct stat infos;
        if (lstat(resolu, &infos) == 0) {
            return -1;
        }
    }

    if (!est_dans_racine(racine, resolu) || strlen(resolu) >= taille_sortie) {
        return -1;
    }
    strcpy(sortie, resolu);
    return 0;
}

/**
 * @brief Envoie au client le contenu d'un dossier.
 *
 * Un MSG_ELEMENT par fichier ou sous-dossier (nom, type, taille, droits),
 * puis MSG_FIN_LISTE. Les liens symboliques et fichiers spéciaux sont ignorés,
 * comme dans le module transfert.
 *
 * @param fd connexion avec le client
 * @param chemin_absolu dossier à lister, déjà vérifié par fichiers_resoudre_chemin
 * @return 0 si la réponse a été envoyée (liste ou MSG_ERREUR), -1 si la connexion a échoué
 */
int fichiers_lister(int fd, const char *chemin_absolu) {
    if (chemin_absolu == NULL) {
        return -1;
    }
    DIR *dossier = opendir(chemin_absolu);
    if (dossier == NULL) {
        return reseau_envoyer_erreur(fd, ERR_PERMISSION, "dossier illisible");
    }

    info_element info;
    uint8_t tampon[TAILLE_FIXE_ELEMENT + LONGUEUR_CHEMIN_MAX];
    int resultat = 0;
    struct dirent *entree;
    while ((entree = readdir(dossier)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        char chemin[PATH_MAX];
        int n = snprintf(chemin, sizeof(chemin), "%s/%s", chemin_absolu, entree->d_name);
        struct stat infos;
        if (n < 0 || (size_t)n >= sizeof(chemin) || lstat(chemin, &infos) != 0) {
            continue;
        }
        if (!S_ISREG(infos.st_mode) && !S_ISDIR(infos.st_mode)) {
            continue;
        }

        memset(&info, 0, sizeof(info));
        info.type = S_ISDIR(infos.st_mode) ? ELEMENT_DOSSIER : ELEMENT_FICHIER;
        info.mode = (uint32_t)(infos.st_mode & 0777);
        info.taille = S_ISDIR(infos.st_mode) ? 0 : (uint64_t)infos.st_size;
        strncpy(info.chemin, entree->d_name, LONGUEUR_CHEMIN_MAX - 1);

        int octets = protocole_encoder_info(&info, tampon, sizeof(tampon));
        if (octets < 0 ||
            reseau_envoyer_message(fd, MSG_ELEMENT, 0, tampon, (uint32_t)octets) != 0) {
            resultat = -1;
            break;
        }
    }
    closedir(dossier);

    if (resultat != 0) {
        return -1;
    }
    return reseau_envoyer_message(fd, MSG_FIN_LISTE, 0, NULL, 0);
}

/**
 * @brief Supprime un fichier, ou un dossier avec tout son contenu.
 * @param chemin_absolu chemin déjà vérifié par fichiers_resoudre_chemin
 * @return 0 si tout est supprimé, -1 sinon
 */
int fichiers_supprimer_recursif(const char *chemin_absolu) {
    if (chemin_absolu == NULL) {
        return -1;
    }

    // lstat et pas stat : on supprime un lien, jamais ce vers quoi il pointe
    struct stat infos;
    if (lstat(chemin_absolu, &infos) != 0) {
        return -1;
    }
    if (!S_ISDIR(infos.st_mode)) {
        return unlink(chemin_absolu) == 0 ? 0 : -1;
    }

    // un dossier doit être vide pour être supprimé : on vide d'abord son contenu
    DIR *dossier = opendir(chemin_absolu);
    if (dossier == NULL) {
        return -1;
    }
    int resultat = 0;
    struct dirent *entree;
    while ((entree = readdir(dossier)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        char chemin[PATH_MAX];
        int n = snprintf(chemin, sizeof(chemin), "%s/%s", chemin_absolu, entree->d_name);
        if (n < 0 || (size_t)n >= sizeof(chemin) || fichiers_supprimer_recursif(chemin) != 0) {
            resultat = -1;
            break;
        }
    }
    closedir(dossier);

    if (resultat == 0 && rmdir(chemin_absolu) != 0) {
        resultat = -1;
    }
    return resultat;
}

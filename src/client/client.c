#include <stdio.h>   
#include <stdlib.h> 
#include <string.h>  
#include <unistd.h>

#include "client/client.h"
#include "reseau/reseau.h"

int client_connecter(const config_client *cfg) {
    if (cfg == NULL || cfg->hote == NULL || cfg->mot_de_passe == NULL) {
        return -1;
    }

    int fd = reseau_connecter(cfg->hote, cfg->port);
    if (fd < 0) {
        return -1;
    }

    uint32_t longueur = (uint32_t)strlen(cfg->mot_de_passe);
    if (reseau_envoyer_message(fd, MSG_AUTH, 0, cfg->mot_de_passe, longueur) != 0) {
        close(fd);
        return -1;
    }

    entete_message reponse;
    void *donnees = NULL;
    if (reseau_recevoir_message(fd, &reponse, &donnees) != 0) {
        close(fd);
        return -1;
    }
    free(donnees);

    if (reponse.type != MSG_OK) {
        fprintf(stderr, "Mot de passe refusé par le serveur\n");
        close(fd);
        return -1;
    }

    return fd;
}

int client_envoyer(int fd, const char *chemin, bool compresser, rappel_progression rappel,
                   void *donnees_utilisateur) {
    if (fd < 0 || chemin == NULL) {
        return -1;
    }

    if (transfert_envoyer_chemin(fd, chemin, compresser, rappel, donnees_utilisateur) != 0) {
        return -1;
    }

    entete_message reponse;
    void *donnees = NULL;
    if (reseau_recevoir_message(fd, &reponse, &donnees) != 0) {
        return -1;
    }
    free(donnees);

    if (reponse.type != MSG_OK) {
        fprintf(stderr, "Le serveur a refusé l'envoi de %s\n", chemin);
        return -1;
    }

    return 0;
}

int client_telecharger(int fd, const char *distant, const char *dossier_local, rappel_progression rappel, void *donnees_utilisateur) {
    if (fd < 0 || distant == NULL) {
        return -1;
    }
    if (dossier_local == NULL) {
        dossier_local = ".";
    }

    uint32_t longueur = (uint32_t)strlen(distant);
    if (reseau_envoyer_message(fd, MSG_TELECHARGER, 0, distant, longueur) != 0) {
        return -1;
    }

    if (transfert_recevoir_chemin(fd, dossier_local, rappel, donnees_utilisateur) != 0) {
        fprintf(stderr, "Échec du téléchargement de %s\n", distant);
        return -1;
    }
    return 0;
}

int client_supprimer(int fd, const char *distant) {
    (void)fd;
    (void)distant;
    return -1; /* TODO [Mathias] : MSG_SUPPRIMER */
}

int client_supprimer(int fd, const char *distant) {
    if (fd < 0 || distant == NULL) {
        return -1;
    }

    uint32_t longueur = (uint32_t)strlen(distant);
    if (reseau_envoyer_message(fd, MSG_SUPPRIMER, 0, distant, longueur) != 0) {
        return -1;
    }

    entete_message reponse;
    void *donnees = NULL;
    if (reseau_recevoir_message(fd, &reponse, &donnees) != 0) {
        return -1;
    }
    free(donnees);   

     if (reponse.type != MSG_OK) {
        fprintf(stderr, "Impossible de supprimer %s sur le serveur\n", distant);
        return -1;
    }

    return 0;
}

void client_liberer_liste(element_distant *elements, size_t nombre) {
    if (elements == NULL) {
        return;
    }
    for (size_t i = 0; i < nombre; ++i) {
        free(elements[i].nom);
    }
    free(elements);
}

void client_deconnecter(int fd) {
    if (fd >= 0) {
        reseau_envoyer_message(fd, MSG_FIN_SESSION, 0, NULL, 0);
        close(fd);
    }
}

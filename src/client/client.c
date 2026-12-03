/**
 * @file client.c
 * @brief Actions de haut niveau du client (à compléter par Mathias).
 */
#include <stdlib.h>
#include <unistd.h>

#include "client/client.h"
#include "reseau/reseau.h"

int client_connecter(const config_client *cfg) {
    (void)cfg;
    return -1; /* TODO [Mathias] : reseau_connecter puis MSG_AUTH */
}

int client_envoyer(int fd, const char *chemin, bool compresser, rappel_progression rappel,
                   void *donnees_utilisateur) {
    (void)fd;
    (void)chemin;
    (void)compresser;
    (void)rappel;
    (void)donnees_utilisateur;
    return -1; /* TODO [Mathias] : MSG_ELEMENT... via transfert_envoyer_chemin */
}

int client_telecharger(int fd, const char *distant, const char *dossier_local,
                       rappel_progression rappel, void *donnees_utilisateur) {
    (void)fd;
    (void)distant;
    (void)dossier_local;
    (void)rappel;
    (void)donnees_utilisateur;
    return -1; /* TODO [Mathias] : MSG_TELECHARGER puis transfert_recevoir_chemin */
}

int client_supprimer(int fd, const char *distant) {
    (void)fd;
    (void)distant;
    return -1; /* TODO [Mathias] : MSG_SUPPRIMER */
}

int client_lister(int fd, const char *distant, element_distant **elements, size_t *nombre) {
    (void)fd;
    (void)distant;
    (void)elements;
    (void)nombre;
    return -1; /* TODO [Mathias] : MSG_LISTER */
}

void client_liberer_liste(element_distant *elements, size_t nombre) {
    if (elements == NULL) {
        return;
    }
    for (size_t i=0; i<nombre; ++i) {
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

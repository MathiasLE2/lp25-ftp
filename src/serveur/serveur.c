/**
 * @file serveur.c
 * @brief Boucle d'écoute, authentification et requêtes (à compléter : à attribuer, Louis ou Antoine).
 */
#include <stdio.h>

#include "reseau/reseau.h"
#include "serveur/serveur.h"

int serveur_lancer(const config_serveur *cfg) {
    if (cfg == NULL) {
        return -1;
    }
    fprintf(stderr, "serveur_lancer : non implémenté\n"); /* TODO [serveur : Louis ou Antoine] */
    return -1;
}

int serveur_traiter_client(int fd, const config_serveur *cfg) {
    (void)fd;
    (void)cfg;
    return -1; /* TODO [serveur : Louis ou Antoine] : MSG_AUTH puis boucle MSG_LISTER / MSG_ELEMENT / MSG_TELECHARGER / MSG_SUPPRIMER / MSG_FIN_SESSION */
}

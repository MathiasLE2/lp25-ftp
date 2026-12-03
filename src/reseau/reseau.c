/**
 * @file reseau.c
 * @brief Implémentation de reseau.h (à compléter : à attribuer, Louis ou Antoine).
 */
#include "reseau/reseau.h"

int reseau_ecouter(uint16_t port, int file_attente) {
    (void)port;
    (void)file_attente;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_accepter(int fd_ecoute) {
    (void)fd_ecoute;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_connecter(const char *hote, uint16_t port) {
    (void)hote;
    (void)port;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_envoyer_tout(int fd, const void *tampon, size_t len) {
    (void)fd;
    (void)tampon;
    (void)len;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_recevoir_tout(int fd, void *tampon, size_t len) {
    (void)fd;
    (void)tampon;
    (void)len;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_envoyer_message(int fd, uint8_t type, uint8_t drapeaux, const void *donnees,
                           uint32_t len) {
    (void)fd;
    (void)type;
    (void)drapeaux;
    (void)donnees;
    (void)len;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_recevoir_message(int fd, entete_message *entete, void **donnees) {
    (void)fd;
    (void)entete;
    (void)donnees;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

int reseau_envoyer_erreur(int fd, code_erreur code, const char *text) {
    (void)fd;
    (void)code;
    (void)text;
    return -1; /* TODO [réseau : Louis ou Antoine] */
}

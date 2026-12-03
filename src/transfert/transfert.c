/**
 * @file transfert.c
 * @brief Implémentation de transfert.h (à compléter par Arthur).
 */
#include "transfert/transfert.h"

uint64_t transfert_taille_totale(const char *chemin) {
    (void)chemin;
    return 0; /* TODO [Arthur] */
}

int transfert_envoyer_chemin(int fd, const char *chemin, bool compresser, rappel_progression rappel,
                             void *donnees_utilisateur) {
    (void)fd;
    (void)chemin;
    (void)compresser;
    (void)rappel;
    (void)donnees_utilisateur;
    return -1; /* TODO [Arthur] */
}

int transfert_recevoir_chemin(int fd, const char *dossier_dest, rappel_progression rappel,
                              void *donnees_utilisateur) {
    (void)fd;
    (void)dossier_dest;
    (void)rappel;
    (void)donnees_utilisateur;
    return -1; /* TODO [Arthur] */
}

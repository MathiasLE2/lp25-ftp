/**
 * @file fichiers.c
 * @brief Opérations sur le système de fichiers du serveur (à compléter : à attribuer, Louis ou Antoine).
 */
#include "serveur/serveur.h"

int fichiers_resoudre_chemin(const char *racine, const char *relatif, char *sortie,
                             size_t taille_sortie) {
    (void)racine;
    (void)relatif;
    (void)sortie;
    (void)taille_sortie;
    return -1; /* TODO [serveur : Louis ou Antoine] : realpath() + vérifier le préfixe racine */
}

int fichiers_lister(int fd, const char *chemin_absolu) {
    (void)fd;
    (void)chemin_absolu;
    return -1; /* TODO [serveur : Louis ou Antoine] : opendir / readdir / stat */
}

int fichiers_supprimer_recursif(const char *chemin_absolu) {
    (void)chemin_absolu;
    return -1; /* TODO [serveur : Louis ou Antoine] : nftw() avec FTW_DEPTH */
}

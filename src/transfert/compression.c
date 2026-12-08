/**
 * @file compression.c
 * @brief Compression des blocs avec zlib (Arthur).
 */
#include <stdlib.h>
#include <zlib.h>

#include "transfert/compression.h"

/**
 * @brief Compresse un bloc de données avec zlib.
 *
 * @param src Données brutes à compresser.
 * @param longueur_src Taille de src en octets.
 * @param dst Reçoit un tampon alloué contenant les données compressées
 *            (à libérer avec free par l'appelant).
 * @param longueur_dst Reçoit la taille réelle des données compressées.
 * @return 0 en cas de succès, -1 en cas d'erreur (*dst vaut alors NULL).
 */
int compresser_bloc(const uint8_t *src, uint32_t longueur_src, uint8_t **dst,
                    uint32_t *longueur_dst) {
    if (dst == NULL || longueur_dst == NULL) {
        return -1;
    }
    *dst = NULL;
    *longueur_dst = 0;

    /* src peut être NULL seulement si le bloc est vide */
    if (src == NULL && longueur_src > 0) {
        return -1;
    }

    /* Taille maximale possible après compression (cas d'un bloc incompressible) */
    uLongf capacite = compressBound(longueur_src);
    uint8_t *tampon = malloc(capacite);
    if (tampon == NULL) {
        return -1;
    }

    /* capacite est mis à jour par zlib avec la taille réellement écrite */
    int retour = compress2(tampon, &capacite, src, longueur_src, Z_DEFAULT_COMPRESSION);
    if (retour != Z_OK) {
        free(tampon);
        return -1;
    }

    *dst = tampon;
    *longueur_dst = (uint32_t)capacite;
    return 0;
}

/**
 * @brief Décompresse un bloc compressé avec compresser_bloc.
 *
 * @param src Données compressées.
 * @param longueur_src Taille de src en octets.
 * @param longueur_brute Taille attendue des données d'origine.
 * @param dst Reçoit un tampon alloué contenant les données décompressées
 *            (à libérer avec free par l'appelant).
 * @return 0 en cas de succès, -1 en cas d'erreur (données corrompues, taille
 *         inattendue, mémoire insuffisante). *dst vaut alors NULL.
 */
int decompresser_bloc(const uint8_t *src, uint32_t longueur_src, uint32_t longueur_brute,
                      uint8_t **dst) {
    if (dst == NULL) {
        return -1;
    }
    *dst = NULL;

    if (src == NULL || longueur_src == 0) {
        return -1;
    }

    /* malloc(0) a un comportement non portable : on alloue au moins 1 octet */
    size_t taille_tampon = (longueur_brute > 0) ? longueur_brute : 1;
    uint8_t *tampon = malloc(taille_tampon);
    if (tampon == NULL) {
        return -1;
    }

    /* taille_sortie est mis à jour par zlib avec la taille réellement décompressée */
    uLongf taille_sortie = longueur_brute;
    int retour = uncompress(tampon, &taille_sortie, src, longueur_src);
    if (retour != Z_OK || taille_sortie != longueur_brute) {
        free(tampon);
        return -1;
    }

    *dst = tampon;
    return 0;
}

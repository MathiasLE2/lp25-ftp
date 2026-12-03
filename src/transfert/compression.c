/**
 * @file compression.c
 * @brief Compression des blocs avec zlib (à compléter par Arthur).
 */
#include <zlib.h>

#include "transfert/compression.h"

int compresser_bloc(const uint8_t *src, uint32_t longueur_src, uint8_t **dst,
                    uint32_t *longueur_dst) {
    (void)src;
    (void)longueur_src;
    (void)dst;
    (void)longueur_dst;
    return -1; /* TODO [Arthur] : compressBound() puis compress2() */
}

int decompresser_bloc(const uint8_t *src, uint32_t longueur_src, uint32_t longueur_brute,
                      uint8_t **dst) {
    (void)src;
    (void)longueur_src;
    (void)longueur_brute;
    (void)dst;
    return -1; /* TODO [Arthur] : uncompress() */
}

/**
 * @file compression.h
 * @brief Compression des blocs avec zlib (responsable : Antoine).
 */
#ifndef COMPRESSION_H
#define COMPRESSION_H

#include <stdint.h>

/** Compresse src. *dst est alloué (à libérer). Retourne 0 ou -1. */
int compresser_bloc(const uint8_t *src, uint32_t longueur_src, uint8_t **dst,
                    uint32_t *longueur_dst);

/** Décompresse src dont la taille d'origine vaut longueur_brute. *dst est alloué. */
int decompresser_bloc(const uint8_t *src, uint32_t longueur_src, uint32_t longueur_brute,
                      uint8_t **dst);

#endif

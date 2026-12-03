/**
 * @file compress.h
 * @brief Compression des chunks avec zlib (responsable : Antoine).
 */
#ifndef COMPRESS_H
#define COMPRESS_H

#include <stdint.h>

/** Compresse src. *dst est alloué (à libérer). Retourne 0 ou -1. */
int compress_chunk(const uint8_t *src, uint32_t src_len, uint8_t **dst, uint32_t *dst_len);

/** Décompresse src dont la taille d'origine vaut raw_len. *dst est alloué. */
int decompress_chunk(const uint8_t *src, uint32_t src_len, uint32_t raw_len, uint8_t **dst);

#endif

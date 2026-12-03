/**
 * @file compress.c
 * @brief Compression des chunks avec zlib (à compléter par Antoine).
 */
#include <zlib.h>

#include "transfer/compress.h"

int compress_chunk(const uint8_t *src, uint32_t src_len, uint8_t **dst, uint32_t *dst_len) {
    (void)src;
    (void)src_len;
    (void)dst;
    (void)dst_len;
    return -1; /* TODO : compressBound() puis compress2() */
}

int decompress_chunk(const uint8_t *src, uint32_t src_len, uint32_t raw_len, uint8_t **dst) {
    (void)src;
    (void)src_len;
    (void)raw_len;
    (void)dst;
    return -1; /* TODO : uncompress() */
}

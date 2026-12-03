/**
 * @file protocol.c
 * @brief Sérialisation des en-têtes et des entrées (à compléter par Mathias).
 *
 * Astuce : écrire des petits helpers put_u32 / get_u32 / put_u64 / get_u64
 * qui découpent l'entier octet par octet, ce qui évite tout problème
 * d'alignement ou d'endianness.
 */
#include "common/protocol.h"

void proto_encode_header(const msg_header *hdr, uint8_t *out) {
    (void)hdr;
    (void)out;
    /* TODO : out[0] = type, out[1] = flags, out[2..3] = 0, out[4..7] = length */
}

void proto_decode_header(const uint8_t *in, msg_header *hdr) {
    (void)in;
    (void)hdr;
    /* TODO */
}

size_t proto_encode_entry(const entry_info *entry, uint8_t *buf, size_t buf_size) {
    (void)entry;
    (void)buf;
    (void)buf_size;
    return 0; /* TODO */
}

int proto_decode_entry(const uint8_t *buf, size_t len, entry_info *entry) {
    (void)buf;
    (void)len;
    (void)entry;
    return -1; /* TODO : vérifier len et path_len < MAX_PATH_LEN */
}

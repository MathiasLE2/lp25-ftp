/**
 * @file fs_ops.c
 * @brief Opérations sur le système de fichiers du serveur (à compléter par Louis).
 */
#include "server/server.h"

int fs_resolve_safe(const char *root, const char *rel, char *out, size_t out_size) {
    (void)root;
    (void)rel;
    (void)out;
    (void)out_size;
    return -1; /* TODO : realpath() + vérifier le préfixe root */
}

int fs_list(int fd, const char *abs_path) {
    (void)fd;
    (void)abs_path;
    return -1; /* TODO : opendir / readdir / stat */
}

int fs_delete_recursive(const char *abs_path) {
    (void)abs_path;
    return -1; /* TODO : nftw() avec FTW_DEPTH */
}

/**
 * @file transfer.c
 * @brief Implémentation de transfer.h (à compléter par Antoine).
 */
#include "transfer/transfer.h"

uint64_t transfer_total_size(const char *path) {
    (void)path;
    return 0; /* TODO */
}

int transfer_send_path(int fd, const char *path, bool compress, progress_cb cb, void *user_data) {
    (void)fd;
    (void)path;
    (void)compress;
    (void)cb;
    (void)user_data;
    return -1; /* TODO */
}

int transfer_recv_path(int fd, const char *dest_dir, progress_cb cb, void *user_data) {
    (void)fd;
    (void)dest_dir;
    (void)cb;
    (void)user_data;
    return -1; /* TODO */
}

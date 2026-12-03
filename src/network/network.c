/**
 * @file network.c
 * @brief Implémentation de network.h (à compléter par Mathias).
 */
#include "network/network.h"

int net_listen(uint16_t port, int backlog) {
    (void)port;
    (void)backlog;
    return -1; /* TODO */
}

int net_accept(int listen_fd) {
    (void)listen_fd;
    return -1; /* TODO */
}

int net_connect(const char *host, uint16_t port) {
    (void)host;
    (void)port;
    return -1; /* TODO */
}

int net_send_all(int fd, const void *buf, size_t len) {
    (void)fd;
    (void)buf;
    (void)len;
    return -1; /* TODO */
}

int net_recv_all(int fd, void *buf, size_t len) {
    (void)fd;
    (void)buf;
    (void)len;
    return -1; /* TODO */
}

int net_send_msg(int fd, uint8_t type, uint8_t flags, const void *payload, uint32_t len) {
    (void)fd;
    (void)type;
    (void)flags;
    (void)payload;
    (void)len;
    return -1; /* TODO */
}

int net_recv_msg(int fd, msg_header *hdr, void **payload) {
    (void)fd;
    (void)hdr;
    (void)payload;
    return -1; /* TODO */
}

int net_send_error(int fd, err_code code, const char *text) {
    (void)fd;
    (void)code;
    (void)text;
    return -1; /* TODO */
}

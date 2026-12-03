/**
 * @file client.c
 * @brief Actions de haut niveau du client (à compléter par Mathias).
 */
#include <stdlib.h>
#include <unistd.h>

#include "client/client.h"
#include "network/network.h"

int client_connect(const client_config *cfg) {
    (void)cfg;
    return -1; /* TODO : net_connect puis MSG_AUTH */
}

int client_upload(int fd, const char *path, bool compress, progress_cb cb, void *user_data) {
    (void)fd;
    (void)path;
    (void)compress;
    (void)cb;
    (void)user_data;
    return -1; /* TODO : MSG_PUT puis transfer_send_path */
}

int client_download(int fd, const char *remote, const char *local_dir, progress_cb cb,
                    void *user_data) {
    (void)fd;
    (void)remote;
    (void)local_dir;
    (void)cb;
    (void)user_data;
    return -1; /* TODO : MSG_GET puis transfer_recv_path */
}

int client_remove(int fd, const char *remote) {
    (void)fd;
    (void)remote;
    return -1; /* TODO : MSG_DELETE */
}

int client_list(int fd, const char *remote, remote_entry **entries, size_t *count) {
    (void)fd;
    (void)remote;
    (void)entries;
    (void)count;
    return -1; /* TODO : MSG_LIST */
}

void client_free_list(remote_entry *entries, size_t count) {
    if (entries == NULL) {
        return;
    }
    for (size_t i=0; i<count; ++i) {
        free(entries[i].name);
    }
    free(entries);
}

void client_disconnect(int fd) {
    if (fd >= 0) {
        net_send_msg(fd, MSG_BYE, 0, NULL, 0);
        close(fd);
    }
}

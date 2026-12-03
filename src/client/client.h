/**
 * @file client.h
 * @brief Client FTP : connexion et actions de haut niveau (responsable : Mathias).
 */
#ifndef CLIENT_H
#define CLIENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "transfer/transfer.h"

typedef enum {
    MODE_INTERACTIVE = 0,
    MODE_UPLOAD,
    MODE_COMPRESS,
    MODE_DOWNLOAD,
    MODE_REMOVE
} client_mode;

/** Configuration issue de la ligne de commande. */
typedef struct {
    char *host;
    uint16_t port;
    char *password;
    char *source;
    client_mode mode;
    char **targets; /**< éléments distants pour -d / -r */
    int target_count;
} client_config;

/** Élément d'un listing distant. */
typedef struct {
    char *name;
    bool is_dir;
    uint64_t size;
    uint32_t mode;
} remote_entry;

int client_connect(const client_config *cfg);
int client_upload(int fd, const char *path, bool compress, progress_cb cb, void *user_data);
int client_download(int fd, const char *remote, const char *local_dir, progress_cb cb,
                    void *user_data);
int client_remove(int fd, const char *remote);
int client_list(int fd, const char *remote, remote_entry **entries, size_t *count);
void client_free_list(remote_entry *entries, size_t count);
void client_disconnect(int fd);

#endif

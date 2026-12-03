/**
 * @file server.c
 * @brief Boucle d'écoute, authentification et requêtes (à compléter par Louis).
 */
#include <stdio.h>

#include "network/network.h"
#include "server/server.h"

int server_run(const server_config *cfg) {
    if (cfg == NULL) {
        return -1;
    }
    fprintf(stderr, "server_run : non implémenté\n"); /* TODO */
    return -1;
}

int server_handle_client(int fd, const server_config *cfg) {
    (void)fd;
    (void)cfg;
    return -1; /* TODO : AUTH puis boucle LIST / PUT / GET / DELETE / BYE */
}

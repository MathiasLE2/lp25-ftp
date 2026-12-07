/**
 * @file reseau.c
 * @brief Implémentation de reseau.h (à compléter : Poste 1).
 */
#include "reseau/reseau.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <stdio.h>

int reseau_ecouter(uint16_t port, int file_attente) {
    int fd;
    int opt = 1;
    struct sockaddr_in addr;
    if (file_attente <= 0) {
        return -1;
    }
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(fd);
        return -1;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (bind(fd, (const struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }
    if (listen(fd, file_attente) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int reseau_accepter(int fd_ecoute) {
    int fd_client;
    struct sockaddr_in addr_client;
    socklen_t taille_addr;
    if (fd_ecoute < 0) {
        return -1;
    }
    for (;;) {
        taille_addr = sizeof(addr_client);
        fd_client = accept(fd_ecoute, (struct sockaddr *)&addr_client, &taille_addr);
        if (fd_client < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        return fd_client;
    }
}

int reseau_connecter(const char *hote, uint16_t port) {
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    struct addrinfo *courant = NULL;
    char port_str[6];
    int fd = -1;
    int err;
    if (hote == NULL || hote[0] == '\0' || port == 0) {
        return -1;
    }
    err = snprintf(port_str, sizeof(port_str), "%u", (unsigned int)port);
    if (err < 0 || (size_t)err >= sizeof(port_str)) {
        return -1;
    }
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    err = getaddrinfo(hote, port_str, &hints, &res);
    if (err != 0 || res == NULL) {
        return -1;
    }
    for (courant = res; courant != NULL; courant = courant->ai_next) {
        fd = socket(courant->ai_family, courant->ai_socktype, courant->ai_protocol);
        if (fd < 0) {
            continue;
        }
        if (connect(fd, courant->ai_addr, courant->ai_addrlen) == 0) {
            break;
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

int reseau_envoyer_tout(int fd, const void *tampon, size_t len) {
    (void)fd;
    (void)tampon;
    (void)len;
    return -1; /* TODO [Poste 1] */
}

int reseau_recevoir_tout(int fd, void *tampon, size_t len) {
    (void)fd;
    (void)tampon;
    (void)len;
    return -1; /* TODO [Poste 1] */
}

int reseau_envoyer_message(int fd, uint8_t type, uint8_t drapeaux, const void *donnees,
                           uint32_t len) {
    (void)fd;
    (void)type;
    (void)drapeaux;
    (void)donnees;
    (void)len;
    return -1; /* TODO [Poste 1] */
}

int reseau_recevoir_message(int fd, entete_message *entete, void **donnees) {
    (void)fd;
    (void)entete;
    (void)donnees;
    return -1; /* TODO [Poste 1] */
}

int reseau_envoyer_erreur(int fd, code_erreur code, const char *text) {
    (void)fd;
    (void)code;
    (void)text;
    return -1; /* TODO [Poste 1] */
}

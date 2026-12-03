/**
 * @file network.h
 * @brief Communication TCP entre client et serveur (responsable : Mathias).
 */
#ifndef NETWORK_H
#define NETWORK_H

#include <stddef.h>
#include <stdint.h>

#include "common/protocol.h"

/** Ouvre une socket d'écoute sur port. Retourne le fd ou -1. */
int net_listen(uint16_t port, int backlog);

/** Accepte un client. Retourne le fd ou -1. */
int net_accept(int listen_fd);

/** Se connecte à host (IP ou nom DNS). Retourne le fd ou -1. */
int net_connect(const char *host, uint16_t port);

/** Envoie exactement len octets. Retourne 0 ou -1. */
int net_send_all(int fd, const void *buf, size_t len);

/** Reçoit exactement len octets. Retourne 0, ou -1 (erreur ou connexion fermée). */
int net_recv_all(int fd, void *buf, size_t len);

/** Envoie un message complet (en-tête + charge utile). Retourne 0 ou -1. */
int net_send_msg(int fd, uint8_t type, uint8_t flags, const void *payload, uint32_t len);

/**
 * Reçoit un message complet.
 * @param payload reçoit un tampon alloué (NULL si length == 0), à libérer par l'appelant.
 * @return 0 ou -1.
 */
int net_recv_msg(int fd, msg_header *hdr, void **payload);

/** Envoie un MSG_ERR avec un code et un texte. */
int net_send_error(int fd, err_code code, const char *text);

#endif

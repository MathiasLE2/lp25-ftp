/**
 * @file reseau.h
 * @brief Communication TCP entre client et serveur (responsable : à attribuer, Louis ou Antoine).
 */
#ifndef RESEAU_H
#define RESEAU_H

#include <stddef.h>
#include <stdint.h>

#include "commun/protocole.h"

/** Ouvre une socket d'écoute sur port. Retourne le fd ou -1. */
int reseau_ecouter(uint16_t port, int file_attente);

/** Accepte un client. Retourne le fd ou -1. */
int reseau_accepter(int fd_ecoute);

/** Se connecte à hote (IP ou nom DNS). Retourne le fd ou -1. */
int reseau_connecter(const char *hote, uint16_t port);

/** Envoie exactement len octets. Retourne 0 ou -1. */
int reseau_envoyer_tout(int fd, const void *tampon, size_t len);

/** Reçoit exactement len octets. Retourne 0, ou -1 (erreur ou connexion fermée). */
int reseau_recevoir_tout(int fd, void *tampon, size_t len);

/** Envoie un message complet (en-tête + charge utile). Retourne 0 ou -1. */
int reseau_envoyer_message(int fd, uint8_t type, uint8_t drapeaux, const void *donnees,
                           uint32_t len);

/**
 * Reçoit un message complet.
 * @param donnees reçoit un tampon alloué (NULL si longueur == 0), à libérer par l'appelant.
 * @return 0 ou -1.
 */
int reseau_recevoir_message(int fd, entete_message *entete, void **donnees);

/** Envoie un MSG_ERREUR avec un code et un texte. */
int reseau_envoyer_erreur(int fd, code_erreur code, const char *text);

#endif

/**
 * @file server.h
 * @brief Serveur FTP (responsable : Louis).
 */
#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Configuration issue de la ligne de commande. */
typedef struct {
    uint16_t port;
    char *password;
    char *root; /**< chemin absolu résolu par realpath() */
    bool multi;
} server_config;

/** Boucle principale : accept, puis traitement mono ou multi (fork). */
int server_run(const server_config *cfg);

/** Traite toutes les requêtes d'un client jusqu'à MSG_BYE ou déconnexion. */
int server_handle_client(int fd, const server_config *cfg);

/** Vérifie le mot de passe reçu dans MSG_AUTH. Retourne 0 si correct. */
int server_check_password(const server_config *cfg, const char *received, size_t len);

/**
 * Résout rel dans root et refuse toute sortie de la racine (../, liens).
 * @return 0 si out contient un chemin sûr, -1 sinon.
 */
int fs_resolve_safe(const char *root, const char *rel, char *out, size_t out_size);

/** Envoie le listing de abs_path (MSG_LIST_ENTRY... MSG_LIST_END). */
int fs_list(int fd, const char *abs_path);

/** Supprime récursivement un fichier ou dossier. */
int fs_delete_recursive(const char *abs_path);

#endif

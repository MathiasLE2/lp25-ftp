/**
 * @file protocol.h
 * @brief Protocole applicatif commun au client et au serveur.
 *
 * Chaque message est composé d'un en-tête fixe (msg_header) suivi de
 * hdr.length octets de charge utile. Les entiers sont en ordre réseau.
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define DEFAULT_PORT 2121
#define CHUNK_SIZE (64 * 1024)
#define MAX_PATH_LEN 4096
#define MAX_PAYLOAD (CHUNK_SIZE + 1024)

/** Drapeaux de l'en-tête. */
#define FLAG_COMPRESSED 0x01

/** Types de messages échangés. */
typedef enum {
    MSG_AUTH = 1,     /**< client -> serveur : mot de passe */
    MSG_OK,           /**< réponse positive */
    MSG_ERR,          /**< réponse négative : code (uint32_t) + texte */
    MSG_LIST,         /**< demande du contenu d'un dossier distant */
    MSG_LIST_ENTRY,   /**< une entrée de listing (wire_entry + nom) */
    MSG_LIST_END,     /**< fin de listing */
    MSG_PUT,          /**< début d'un envoi vers le serveur */
    MSG_GET,          /**< demande de téléchargement */
    MSG_ENTRY,        /**< annonce d'un fichier ou dossier (wire_entry + chemin) */
    MSG_CHUNK,        /**< bloc de données */
    MSG_ENTRY_END,    /**< fin d'un fichier */
    MSG_TRANSFER_END, /**< fin du transfert */
    MSG_DELETE,       /**< suppression d'un élément distant */
    MSG_BYE           /**< fin de session */
} msg_type;

/** Codes d'erreur transportés par MSG_ERR. */
typedef enum {
    ERR_NONE = 0,
    ERR_AUTH,
    ERR_NOT_FOUND,
    ERR_PERMISSION,
    ERR_BAD_PATH,
    ERR_IO,
    ERR_PROTOCOL,
    ERR_BUSY
} err_code;

/** Type d'un élément du système de fichiers. */
typedef enum {
    ENTRY_FILE = 0,
    ENTRY_DIR = 1
} entry_type;

/** En-tête de chaque message (8 octets sur le fil). */
typedef struct {
    uint8_t type;      /**< msg_type */
    uint8_t flags;     /**< FLAG_* */
    uint16_t reserved; /**< 0 */
    uint32_t length;   /**< taille de la charge utile */
} msg_header;

/**
 * Description d'un élément, envoyée dans MSG_LIST_ENTRY et MSG_ENTRY,
 * suivie de name_len octets (nom ou chemin relatif, sans '\0').
 */
typedef struct {
    uint8_t type;      /**< entry_type */
    uint8_t pad[3];
    uint32_t mode;     /**< droits Unix (st_mode & 0777) */
    uint64_t size;     /**< taille en octets (0 pour un dossier) */
    uint32_t name_len; /**< longueur du nom qui suit */
} wire_entry;

#endif

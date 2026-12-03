/**
 * @file protocol.h
 * @brief Protocole applicatif commun au client et au serveur (responsable : Mathias).
 *
 * Chaque message = un en-tête de HEADER_SIZE octets puis length octets de
 * charge utile. Les structures ci-dessous sont la forme « en mémoire » ;
 * elles ne sont JAMAIS envoyées telles quelles : on passe par les fonctions
 * proto_encode_* / proto_decode_* qui écrivent chaque champ en ordre réseau.
 */
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#define DEFAULT_PORT 2121
#define CHUNK_SIZE (64 * 1024)
#define MAX_PATH_LEN 4096
#define HEADER_SIZE 8                     /**< taille de l'en-tête sur le fil */
#define ENTRY_FIXED_SIZE 17               /**< type(1) + mode(4) + size(8) + path_len(4) */
#define MAX_PAYLOAD (CHUNK_SIZE + 1024)   /**< au-delà : message refusé */

/** Drapeaux de l'en-tête. */
#define FLAG_COMPRESSED 0x01

/** Types de messages (12). */
typedef enum {
    MSG_AUTH = 1,     /**< C -> S : mot de passe */
    MSG_OK,           /**< réponse positive */
    MSG_ERR,          /**< réponse négative : code (4 octets) + texte */
    MSG_LIST,         /**< C -> S : chemin du dossier à lister */
    MSG_LIST_END,     /**< S -> C : fin du listing (après N MSG_ENTRY) */
    MSG_GET,          /**< C -> S : chemin de l'élément à télécharger */
    MSG_DELETE,       /**< C -> S : chemin de l'élément à supprimer */
    MSG_ENTRY,        /**< annonce d'un fichier ou dossier (entry_info encodée) */
    MSG_CHUNK,        /**< bloc de données (compressé si FLAG_COMPRESSED) */
    MSG_ENTRY_END,    /**< fin d'un fichier */
    MSG_TRANSFER_END, /**< fin d'un envoi ou d'un téléchargement */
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

/** En-tête d'un message. */
typedef struct {
    uint8_t type;    /**< msg_type */
    uint8_t flags;   /**< FLAG_* */
    uint32_t length; /**< taille de la charge utile */
} msg_header;

/** Description d'un élément (listing ou transfert). */
typedef struct {
    entry_type type;
    uint32_t mode;             /**< droits Unix (st_mode & 0777) */
    uint64_t size;             /**< taille en octets (0 pour un dossier) */
    char path[MAX_PATH_LEN];   /**< nom (listing) ou chemin relatif (transfert) */
} entry_info;

/** Écrit hdr dans out (HEADER_SIZE octets, ordre réseau). */
void proto_encode_header(const msg_header *hdr, uint8_t *out);

/** Lit un en-tête depuis in (HEADER_SIZE octets). */
void proto_decode_header(const uint8_t *in, msg_header *hdr);

/**
 * Encode entry dans buf.
 * @return nombre d'octets écrits, ou 0 si buf_size est trop petit.
 */
size_t proto_encode_entry(const entry_info *entry, uint8_t *buf, size_t buf_size);

/** Décode une entry_info. Retourne 0, ou -1 si la charge utile est invalide. */
int proto_decode_entry(const uint8_t *buf, size_t len, entry_info *entry);

#endif

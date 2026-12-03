/**
 * @file transfer.h
 * @brief Envoi et réception de fichiers et dossiers par chunks (responsable : Antoine).
 */
#ifndef TRANSFER_H
#define TRANSFER_H

#include <stdbool.h>
#include <stdint.h>

/** Statistiques de progression, utilisées notamment par l'animation. */
typedef struct {
    uint64_t bytes_done;  /**< octets utiles transférés */
    uint64_t bytes_total; /**< total prévu */
    double elapsed_s;     /**< temps écoulé */
    double rate_bps;      /**< débit mesuré en octets/s */
    bool compressed;      /**< transfert compressé (Sonic) ou brut (Mario) */
} transfer_stats;

/** Fonction appelée après chaque chunk. */
typedef void (*progress_cb)(const transfer_stats *stats, void *user_data);

/** Taille totale (récursive) d'un fichier ou dossier, ou 0 en cas d'erreur. */
uint64_t transfer_total_size(const char *path);

/**
 * Envoie path (fichier ou dossier) : séquence ENTRY / CHUNK / ENTRY_END
 * puis TRANSFER_END. cb peut être NULL.
 */
int transfer_send_path(int fd, const char *path, bool compress, progress_cb cb, void *user_data);

/** Reçoit une séquence envoyée par transfer_send_path et la recrée dans dest_dir. */
int transfer_recv_path(int fd, const char *dest_dir, progress_cb cb, void *user_data);

/** Compresse src (zlib). *dst est alloué. Retourne 0 ou -1. */
int compress_chunk(const uint8_t *src, uint32_t src_len, uint8_t **dst, uint32_t *dst_len);

/** Décompresse src dont la taille d'origine vaut raw_len. *dst est alloué. */
int decompress_chunk(const uint8_t *src, uint32_t src_len, uint32_t raw_len, uint8_t **dst);

#endif

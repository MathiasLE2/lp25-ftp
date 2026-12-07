/**
 * @file protocole.c
 * @brief Sérialisation et désérialisation du protocole LP25 FTP.
 */
#include "commun/protocole.h"

#include <limits.h>
#include <string.h>

/**
 * @brief Écrit un entier 32 bits non signé en big-endian dans un tampon.
 *
 * @param dst Tampon de destination d'au moins 4 octets.
 * @param val Valeur 32 bits en ordre hôte.
 */
static void ecrire_u32(uint8_t *dst, uint32_t val) {
    if (dst == NULL) {
        return;
    }

    dst[0] = (uint8_t)((val >> 24) & 0xFFU);
    dst[1] = (uint8_t)((val >> 16) & 0xFFU);
    dst[2] = (uint8_t)((val >> 8) & 0xFFU);
    dst[3] = (uint8_t)(val & 0xFFU);
}

/**
 * @brief Lit un entier 32 bits non signé encodé en big-endian depuis un tampon.
 *
 * @param src Tampon source d'au moins 4 octets.
 * @return Valeur 32 bits en ordre hôte.
 */
static uint32_t lire_u32(const uint8_t *src) {
    if (src == NULL) {
        return 0;
    }

    return ((uint32_t)src[0] << 24) | ((uint32_t)src[1] << 16) | ((uint32_t)src[2] << 8) |
           (uint32_t)src[3];
}

/**
 * @brief Écrit un entier 64 bits non signé en big-endian dans un tampon.
 *
 * @param dst Tampon de destination d'au moins 8 octets.
 * @param val Valeur 64 bits en ordre hôte.
 */
static void ecrire_u64(uint8_t *dst, uint64_t val) {
    if (dst == NULL) {
        return;
    }

    dst[0] = (uint8_t)((val >> 56) & 0xFFULL);
    dst[1] = (uint8_t)((val >> 48) & 0xFFULL);
    dst[2] = (uint8_t)((val >> 40) & 0xFFULL);
    dst[3] = (uint8_t)((val >> 32) & 0xFFULL);
    dst[4] = (uint8_t)((val >> 24) & 0xFFULL);
    dst[5] = (uint8_t)((val >> 16) & 0xFFULL);
    dst[6] = (uint8_t)((val >> 8) & 0xFFULL);
    dst[7] = (uint8_t)(val & 0xFFULL);
}

/**
 * @brief Lit un entier 64 bits non signé encodé en big-endian depuis un tampon.
 *
 * @param src Tampon source d'au moins 8 octets.
 * @return Valeur 64 bits en ordre hôte.
 */
static uint64_t lire_u64(const uint8_t *src) {
    if (src == NULL) {
        return 0;
    }

    return ((uint64_t)src[0] << 56) | ((uint64_t)src[1] << 48) | ((uint64_t)src[2] << 40) |
           ((uint64_t)src[3] << 32) | ((uint64_t)src[4] << 24) | ((uint64_t)src[5] << 16) |
           ((uint64_t)src[6] << 8) | (uint64_t)src[7];
}

/**
 * @brief Sérialise un en-tête de message en octets réseau (TAILLE_ENTETE octets).
 *
 * @param entete Structure d'en-tête source.
 * @param dst Tampon de destination d'au moins TAILLE_ENTETE octets.
 */
void protocole_encoder_entete(const entete_message *entete, uint8_t *dst) {
    if (entete == NULL || dst == NULL) {
        return;
    }

    dst[0] = entete->type;
    dst[1] = entete->drapeaux;
    dst[2] = 0;
    dst[3] = 0;
    ecrire_u32(&dst[4], entete->longueur);
}

/**
 * @brief Désérialise un en-tête de message depuis un tampon réseau.
 *
 * @param src Tampon source d'au moins TAILLE_ENTETE octets.
 * @param entete Structure d'en-tête de destination.
 */
void protocole_decoder_entete(const uint8_t *src, entete_message *entete) {
    if (src == NULL || entete == NULL) {
        return;
    }

    entete->type = src[0];
    entete->drapeaux = src[1];
    entete->longueur = lire_u32(&src[4]);
}

/**
 * @brief Sérialise une structure info_element dans un tampon binaire.
 *
 * @param info Structure décrivant l'élément (fichier, dossier, etc.).
 * @param dst Tampon de destination.
 * @param cap Capacité disponible dans dst en octets.
 * @return Nombre d'octets écrits, ou -1 en cas d'erreur ou de capacité insuffisante.
 */
int protocole_encoder_info(const info_element *info, uint8_t *dst, size_t cap) {
    size_t chemin_len;
    size_t taille_totale;

    if (info == NULL || dst == NULL) {
        return -1;
    }

    chemin_len = strlen(info->chemin);
    if (chemin_len >= LONGUEUR_CHEMIN_MAX) {
        return -1;
    }

    taille_totale = (size_t)TAILLE_FIXE_ELEMENT + chemin_len;
    if (cap < taille_totale || taille_totale > (size_t)INT_MAX) {
        return -1;
    }

    dst[0] = (uint8_t)info->type;
    ecrire_u32(&dst[1], info->mode);
    ecrire_u64(&dst[5], info->taille);
    ecrire_u32(&dst[13], (uint32_t)chemin_len);
    memcpy(&dst[TAILLE_FIXE_ELEMENT], info->chemin, chemin_len);

    return (int)taille_totale;
}

/**
 * @brief Désérialise un tampon binaire vers une structure info_element.
 *
 * @param src Tampon source contenant les données sérialisées.
 * @param len Taille disponible dans src en octets.
 * @param info Structure de destination à remplir.
 * @return Nombre d'octets lus, ou -1 en cas de données invalides ou tronquées.
 */
int protocole_decoder_info(const uint8_t *src, size_t len, info_element *info) {
    uint32_t chemin_len;
    size_t taille_totale;

    if (src == NULL || info == NULL || len < (size_t)TAILLE_FIXE_ELEMENT) {
        return -1;
    }

    info->type = (type_element)src[0];
    info->mode = lire_u32(&src[1]);
    info->taille = lire_u64(&src[5]);
    chemin_len = lire_u32(&src[13]);

    if ((size_t)chemin_len >= LONGUEUR_CHEMIN_MAX) {
        return -1;
    }

    taille_totale = (size_t)TAILLE_FIXE_ELEMENT + (size_t)chemin_len;
    if (len < taille_totale || taille_totale > (size_t)INT_MAX) {
        return -1;
    }

    memcpy(info->chemin, &src[TAILLE_FIXE_ELEMENT], (size_t)chemin_len);
    info->chemin[chemin_len] = '\0';

    return (int)taille_totale;
}

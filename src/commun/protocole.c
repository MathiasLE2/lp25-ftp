/**
 * @file protocole.c
 * @brief Sérialisation et désérialisation du protocole LP25 FTP.
 */
#include "commun/protocole.h"
#include <string.h>

/**
 * @brief Écrit un entier 32 bits en big-endian dans un tampon.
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
 * @brief Lit un entier 32 bits encodé en big-endian depuis un tampon.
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
 * @brief Écrit un entier 64 bits en big-endian dans un tampon.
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
 * @brief Lit un entier 64 bits encodé en big-endian depuis un tampon.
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
 * @brief Encode la structure entete_message sur TAILLE_ENTETE octets.
 *
 * @param entete En-tête à sérialiser.
 * @param dst Tampon de destination d'au moins TAILLE_ENTETE octets.
 */
void protocole_encoder_entete(const entete_message *entete, uint8_t *sortie) {
    if (entete == NULL || sortie == NULL) {
        return;
    }

    sortie[0] = entete->type;
    sortie[1] = entete->drapeaux;
    sortie[2] = 0;
    sortie[3] = 0;
    ecrire_u32(&sortie[4], entete->longueur);
}

/**
 * @brief Décode TAILLE_ENTETE octets vers une structure entete_message.
 *
 * @param src Tampon source d'au moins TAILLE_ENTETE octets.
 * @param entete Structure d'en-tête à remplir.
 */
void protocole_decoder_entete(const uint8_t *entree, entete_message *entete) {
    if (entree == NULL || entete == NULL) {
        return;
    }

    entete->type = entree[0];
    entete->drapeaux = entree[1];
    entete->longueur = lire_u32(&entree[4]);
}

/**
 * @brief Encode une structure info_element en format filaire big-endian.
 *
 * @param info Élément à sérialiser.
 * @param dst Tampon de destination.
 * @param cap Taille maximale disponible dans dst.
 * @return Nombre d'octets écrits, ou -1 en cas d'erreur.
 */
size_t protocole_encoder_element(const info_element *element, uint8_t *tampon,
                                 size_t taille_tampon) {
    size_t chemin_len;
    size_t taille_totale;

    if (element == NULL || tampon == NULL) {
        return 0;
    }

    chemin_len = strlen(element->chemin);
    if (chemin_len >= LONGUEUR_CHEMIN_MAX) {
        return 0;
    }

    taille_totale = (size_t)TAILLE_FIXE_ELEMENT + chemin_len;
    if (taille_tampon < taille_totale) {
        return 0;
    }

    tampon[0] = (uint8_t)element->type;
    ecrire_u32(&tampon[1], element->mode);
    ecrire_u64(&tampon[5], element->taille);
    ecrire_u32(&tampon[13], (uint32_t)chemin_len);
    memcpy(&tampon[TAILLE_FIXE_ELEMENT], element->chemin, chemin_len);

    return taille_totale;
}

/**
 * @brief Décode un élément info_element depuis un flux d'octets sérialisé.
 *
 * @param src Tampon source.
 * @param len Nombre d'octets disponibles dans src.
 * @param info Structure info_element à remplir.
 * @return Nombre d'octets consommés, ou -1 en cas d'erreur.
 */
int protocole_decoder_element(const uint8_t *tampon, size_t len, info_element *element) {
    uint32_t chemin_len;
    size_t taille_totale;

    if (tampon == NULL || element == NULL || len < (size_t)TAILLE_FIXE_ELEMENT) {
        return -1;
    }

    element->type = (type_element)tampon[0];
    element->mode = lire_u32(&tampon[1]);
    element->taille = lire_u64(&tampon[5]);
    chemin_len = lire_u32(&tampon[13]);

    if ((size_t)chemin_len >= LONGUEUR_CHEMIN_MAX) {
        return -1;
    }

    taille_totale = (size_t)TAILLE_FIXE_ELEMENT + (size_t)chemin_len;
    if (len < taille_totale) {
        return -1;
    }

    memcpy(element->chemin, &tampon[TAILLE_FIXE_ELEMENT], (size_t)chemin_len);
    element->chemin[chemin_len] = '\0';

    return 0;
}

/**
 * @file protocole.c
 */
#include "commun/protocole.h"
#include <string.h>

/* Fonctions découpant les entiers octets par octets, en 32 et 64 bits */
static void ecrire_u32(uint8_t *dst, uint32_t val) {
    if (dst == NULL) {
        return;
    }

    dst[0] = (uint8_t)((val >> 24) & 0xFFU);
    dst[1] = (uint8_t)((val >> 16) & 0xFFU);
    dst[2] = (uint8_t)((val >> 8) & 0xFFU);
    dst[3] = (uint8_t)(val & 0xFFU);
}

static uint32_t lire_u32(const uint8_t *src) {
    if (src == NULL) {
        return 0;
    }

    return ((uint32_t)src[0] << 24) | ((uint32_t)src[1] << 16) | ((uint32_t)src[2] << 8) |
           (uint32_t)src[3];
}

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

static uint64_t lire_u64(const uint8_t *src) {
    if (src == NULL) {
        return 0;
    }

    return ((uint64_t)src[0] << 56) | ((uint64_t)src[1] << 48) | ((uint64_t)src[2] << 40) |
           ((uint64_t)src[3] << 32) | ((uint64_t)src[4] << 24) | ((uint64_t)src[5] << 16) |
           ((uint64_t)src[6] << 8) | (uint64_t)src[7];
}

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

void protocole_decoder_entete(const uint8_t *entree, entete_message *entete) {
    if (entree == NULL || entete == NULL) {
        return;
    }

    entete->type = entree[0];
    entete->drapeaux = entree[1];
    entete->longueur = lire_u32(&entree[4]);
}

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

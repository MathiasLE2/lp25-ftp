/**
 * @file protocole.c
 * @brief Sérialisation des en-têtes et des entrées (à compléter : Poste 1).
 */
#include "commun/protocole.h"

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

    return ((uint32_t)src[0] << 24) | ((uint32_t)src[1] << 16) | ((uint32_t)src[2] << 8) | (uint32_t)src[3];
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

    return ((uint64_t)src[0] << 56) | ((uint64_t)src[1] << 48) | ((uint64_t)src[2] << 40) | ((uint64_t)src[3] << 32) | ((uint64_t)src[4] << 24) | ((uint64_t)src[5] << 16) | ((uint64_t)src[6] << 8) | (uint64_t)src[7];
}




void protocole_encoder_entete(const entete_message *entete, uint8_t *sortie) {
    (void)entete;
    (void)sortie;
    /* TODO [Poste 1] : sortie[0] = type, sortie[1] = drapeaux, sortie[2..3] = 0, sortie[4..7] = longueur */
}

void protocole_decoder_entete(const uint8_t *entree, entete_message *entete) {
    (void)entree;
    (void)entete;
    /* TODO [Poste 1] */
}

size_t protocole_encoder_element(const info_element *element, uint8_t *tampon,
                                 size_t taille_tampon) {
    (void)element;
    (void)tampon;
    (void)taille_tampon;
    return 0; /* TODO [Poste 1] */
}

int protocole_decoder_element(const uint8_t *tampon, size_t len, info_element *element) {
    (void)tampon;
    (void)len;
    (void)element;
    return -1; /* TODO [Poste 1] : vérifier len et longueur_chemin < LONGUEUR_CHEMIN_MAX */
}

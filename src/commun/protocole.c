/**
 * @file protocole.c
 * @brief Sérialisation des en-têtes et des entrées (à compléter : Poste 1).
 *
 * Astuce : écrire des petits fonctions ecrire_u32 / lire_u32 / ecrire_u64 / lire_u64
 * qui découpent l'entier octet par octet, ce qui évite tout problème
 * d'alignement ou d'endianness.
 */
#include "commun/protocole.h"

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

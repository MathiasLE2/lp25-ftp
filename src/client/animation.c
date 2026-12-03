/**
 * @file animation.c
 * @brief Animations Mario (brut) et Sonic (compressé) (à compléter par Mathias).
 */
#include "client/interface.h"

void animation_progression(const stats_transfert *stats, void *donnees_utilisateur) {
    (void)donnees_utilisateur;
    if (stats == NULL) {
        return;
    }
    /* TODO [Mathias] : vitesse du personnage et nombre de colis selon stats->debit_octets_s */
}

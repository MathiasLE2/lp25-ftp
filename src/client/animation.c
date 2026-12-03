/**
 * @file animation.c
 * @brief Animations Mario (brut) et Sonic (compressé) (à compléter par Arthur).
 */
#include "client/ui.h"

void anim_progress(const transfer_stats *stats, void *user_data) {
    (void)user_data;
    if (stats == NULL) {
        return;
    }
    /* TODO : vitesse du personnage et nombre de colis selon stats->rate_bps */
}

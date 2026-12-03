/**
 * @file ui.h
 * @brief Interface ncurses et animations (responsable : Arthur).
 */
#ifndef UI_H
#define UI_H

#include "client/client.h"
#include "transfer/transfer.h"

/** Lance le menu interactif (deux panneaux : local / serveur). */
int ui_run(int fd, const client_config *cfg);

/** progress_cb qui dessine Mario (brut) ou Sonic (compressé) selon stats->compressed. */
void anim_progress(const transfer_stats *stats, void *user_data);

#endif

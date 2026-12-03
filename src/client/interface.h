/**
 * @file interface.h
 * @brief Interface ncurses et animations (responsable : Mathias).
 */
#ifndef INTERFACE_H
#define INTERFACE_H

#include "client/client.h"
#include "transfert/transfert.h"

/** Lance le menu interactif (deux panneaux : local / serveur). */
int interface_lancer(int fd, const config_client *cfg);

/** rappel_progression qui dessine Mario (brut) ou Sonic (compressé) selon stats->compresse. */
void animation_progression(const stats_transfert *stats, void *donnees_utilisateur);

#endif

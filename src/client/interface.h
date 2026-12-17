#ifndef INTERFACE_H
#define INTERFACE_H

#include "client/client.h"
#include "transfert/transfert.h"

int interface_lancer(int fd, const config_client *cfg);

void animation_progression(const stats_transfert *stats, void *donnees_utilisateur);

void animation_terminer(void);

#endif

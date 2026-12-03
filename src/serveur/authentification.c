/**
 * @file authentification.c
 * @brief Authentification par mot de passe (à compléter : Poste 2).
 */
#include "serveur/serveur.h"

int serveur_verifier_mot_de_passe(const config_serveur *cfg, const char *recu, size_t len) {
    if (cfg == NULL || recu == NULL) {
        return -1;
    }
    (void)len;
    return -1; /* TODO [Poste 2] : comparer longueur puis contenu (attention, recu n'a pas de '\0') */
}

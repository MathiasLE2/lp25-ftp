/**
 * @file authentification.c
 * @brief Authentification par mot de passe.
 */
#include <string.h>

#include "serveur/serveur.h"

/**
 * @brief Vérifie le mot de passe reçu dans MSG_AUTH.
 * @param cfg configuration du serveur
 * @param recu mot de passe reçu (pas terminé par '\0')
 * @param len nombre d'octets reçus
 * @return 0 si le mot de passe est correct, -1 sinon
 */
int serveur_verifier_mot_de_passe(const config_serveur *cfg, const char *recu, size_t len) {
    if (cfg == NULL || cfg->mot_de_passe == NULL || recu == NULL) {
        return -1;
    }
    // recu n'a pas de '\0' donc pas de strcmp : on compare la taille puis len caractères
    if (len != strlen(cfg->mot_de_passe)) {
        return -1;
    }
    if (strncmp(cfg->mot_de_passe, recu, len) != 0) {
        return -1;
    }
    return 0;
}

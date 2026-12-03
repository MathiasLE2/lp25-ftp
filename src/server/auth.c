/**
 * @file auth.c
 * @brief Authentification par mot de passe (à compléter par Louis).
 */
#include "server/server.h"

int server_check_password(const server_config *cfg, const char *received, size_t len) {
    if (cfg == NULL || received == NULL) {
        return -1;
    }
    (void)len;
    return -1; /* TODO : comparer longueur puis contenu (attention, received n'a pas de '\0') */
}

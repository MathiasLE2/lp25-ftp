/**
 * @file reseau.c
 * @brief Implémentation de reseau.h (à compléter : Poste 1).
 */
#include "reseau/reseau.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/**
 * @brief Crée une socket TCP en écoute sur un port local.
 *
 * @param port Numéro de port (ordre hôte).
 * @param file_attente Taille maximale de la file de connexions en attente.
 * @return Descripteur de socket d'écoute (>= 0), ou -1 en cas d'erreur.
 */
int reseau_ecouter(uint16_t port, int file_attente) {
    int fd;
    int opt = 1;
    struct sockaddr_in addr;

    if (file_attente <= 0) {
        return -1;
    }

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(fd);
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(fd, (const struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }

    if (listen(fd, file_attente) < 0) {
        close(fd);
        return -1;
    }

    return fd;
}

/**
 * @brief Accepte une connexion entrante sur une socket en écoute.
 *
 * @param fd_ecoute Descripteur de socket d'écoute.
 * @return Descripteur de socket client (>= 0), ou -1 en cas d'erreur.
 */
int reseau_accepter(int fd_ecoute) {
    int fd_client;
    struct sockaddr_in addr_client;
    socklen_t taille_addr;

    if (fd_ecoute < 0) {
        return -1;
    }

    for (;;) {
        taille_addr = sizeof(addr_client);
        fd_client = accept(fd_ecoute, (struct sockaddr *)&addr_client, &taille_addr);
        if (fd_client < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        return fd_client;
    }
}

/**
 * @brief Établit une connexion TCP vers un hôte (IP ou nom DNS) et un port.
 *
 * @param hote Adresse IP ou nom d'hôte cible.
 * @param port Numéro de port cible (ordre hôte).
 * @return Descripteur de socket connecté (>= 0), ou -1 en cas d'erreur.
 */
int reseau_connecter(const char *hote, uint16_t port) {
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    struct addrinfo *courant = NULL;
    char port_str[6];
    int fd = -1;
    int err;

    if (hote == NULL || hote[0] == '\0' || port == 0) {
        return -1;
    }

    err = snprintf(port_str, sizeof(port_str), "%u", (unsigned int)port);
    if (err < 0 || (size_t)err >= sizeof(port_str)) {
        return -1;
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    err = getaddrinfo(hote, port_str, &hints, &res);
    if (err != 0 || res == NULL) {
        return -1;
    }

    for (courant = res; courant != NULL; courant = courant->ai_next) {
        fd = socket(courant->ai_family, courant->ai_socktype, courant->ai_protocol);
        if (fd < 0) {
            continue;
        }
        if (connect(fd, courant->ai_addr, courant->ai_addrlen) == 0) {
            break;
        }
        close(fd);
        fd = -1;
    }

    freeaddrinfo(res);
    return fd;
}

/**
 * @brief Envoie exactement len octets sur une socket.
 *
 * @param fd Descripteur de socket.
 * @param tampon Données à envoyer.
 * @param len Nombre d'octets à envoyer.
 * @return 0 si tous les octets sont envoyés, -1 en cas d'erreur.
 */
int reseau_envoyer_tout(int fd, const void *tampon, size_t len) {
    const uint8_t *courant;
    size_t restant;
    ssize_t envoye;

    if (fd < 0 || (len > 0 && tampon == NULL)) {
        return -1;
    }

    if (len == 0) {
        return 0;
    }

    courant = (const uint8_t *)tampon;
    restant = len;

    while (restant > 0) {
        envoye = send(fd, courant, restant, 0);
        if (envoye < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (envoye == 0) {
            return -1;
        }
        courant += (size_t)envoye;
        restant -= (size_t)envoye;
    }

    return 0;
}

/**
 * @brief Reçoit exactement len octets depuis une socket.
 *
 * @param fd Descripteur de socket.
 * @param tampon Tampon de réception.
 * @param len Nombre d'octets à recevoir.
 * @return 0 si tous les octets sont reçus, -1 en cas d'erreur ou de fermeture prématurée.
 */
int reseau_recevoir_tout(int fd, void *tampon, size_t len) {
    uint8_t *courant;
    size_t restant;
    ssize_t recu;

    if (fd < 0 || (len > 0 && tampon == NULL)) {
        return -1;
    }

    if (len == 0) {
        return 0;
    }

    courant = (uint8_t *)tampon;
    restant = len;

    while (restant > 0) {
        recu = recv(fd, courant, restant, 0);
        if (recu < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (recu == 0) {
            return -1;
        }
        courant += (size_t)recu;
        restant -= (size_t)recu;
    }

    return 0;
}

/**
 * @brief Envoie un message complet (en-tête + charge utile éventuelle).
 *
 * @param fd Descripteur de socket.
 * @param type Type de message (type_message).
 * @param drapeaux Drapeaux de l'en-tête (DRAPEAU_*).
 * @param donnees Charge utile optionnelle (peut être NULL si len == 0).
 * @param len Taille de la charge utile en octets.
 * @return 0 en cas de succès, -1 en cas d'erreur.
 */
int reseau_envoyer_message(int fd, uint8_t type, uint8_t drapeaux, const void *donnees,
                           uint32_t len) {
    entete_message entete;
    uint8_t tampon_entete[TAILLE_ENTETE];

    if (fd < 0 || len > TAILLE_DONNEES_MAX || (len > 0 && donnees == NULL)) {
        return -1;
    }

    entete.type = type;
    entete.drapeaux = drapeaux;
    entete.longueur = len;

    protocole_encoder_entete(&entete, tampon_entete);

    if (reseau_envoyer_tout(fd, tampon_entete, TAILLE_ENTETE) != 0) {
        return -1;
    }

    if (len > 0) {
        if (reseau_envoyer_tout(fd, donnees, (size_t)len) != 0) {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Reçoit un message complet (en-tête décodé + charge utile allouée si longueur > 0).
 *
 * @param fd Descripteur de socket.
 * @param entete Structure d'en-tête à remplir.
 * @param donnees Pointeur de sortie recevant le tampon alloué (ou NULL si longueur == 0).
 * @return 0 en cas de succès, -1 en cas d'erreur.
 */
int reseau_recevoir_message(int fd, entete_message *entete, void **donnees) {
    uint8_t tampon_entete[TAILLE_ENTETE];
    void *tampon_donnees = NULL;

    if (fd < 0 || entete == NULL || donnees == NULL) {
        return -1;
    }

    *donnees = NULL;

    if (reseau_recevoir_tout(fd, tampon_entete, TAILLE_ENTETE) != 0) {
        return -1;
    }

    protocole_decoder_entete(tampon_entete, entete);

    if (entete->longueur > TAILLE_DONNEES_MAX) {
        return -1;
    }

    if (entete->longueur > 0) {
        tampon_donnees = malloc((size_t)entete->longueur);
        if (tampon_donnees == NULL) {
            return -1;
        }

        if (reseau_recevoir_tout(fd, tampon_donnees, (size_t)entete->longueur) != 0) {
            free(tampon_donnees);
            return -1;
        }
    }

    *donnees = tampon_donnees;
    return 0;
}

/**
 * @brief Envoie un message MSG_ERREUR contenant un code d'erreur et un texte optionnel.
 *
 * @param fd Descripteur de socket.
 * @param code Code d'erreur (code_erreur).
 * @param text Message d'erreur texte optionnel (peut être NULL).
 * @return 0 en cas de succès, -1 en cas d'erreur.
 */
int reseau_envoyer_erreur(int fd, code_erreur code, const char *text) {
    size_t texte_len = 0;
    size_t charge_len;
    uint8_t *charge;

    if (fd < 0) {
        return -1;
    }

    if (text != NULL) {
        texte_len = strlen(text);
    }

    if (texte_len > (size_t)TAILLE_DONNEES_MAX - 4U) {
        return -1;
    }

    charge_len = 4U + texte_len;
    charge = malloc(charge_len);
    if (charge == NULL) {
        return -1;
    }

    charge[0] = (uint8_t)(((uint32_t)code >> 24) & 0xFFU);
    charge[1] = (uint8_t)(((uint32_t)code >> 16) & 0xFFU);
    charge[2] = (uint8_t)(((uint32_t)code >> 8) & 0xFFU);
    charge[3] = (uint8_t)((uint32_t)code & 0xFFU);

    if (texte_len > 0) {
        memcpy(&charge[4], text, texte_len);
    }

    if (reseau_envoyer_message(fd, MSG_ERREUR, 0, charge, (uint32_t)charge_len) != 0) {
        free(charge);
        return -1;
    }

    free(charge);
    return 0;
}

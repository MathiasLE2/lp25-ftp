/**
 * @file client.h
 * @brief Client FTP : connexion et actions de haut niveau (responsable : Mathias).
 */
#ifndef CLIENT_H
#define CLIENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "transfert/transfert.h"

typedef enum {
    MODE_INTERACTIF = 0,
    MODE_ENVOI,
    MODE_ENVOI_COMPRESSE,
    MODE_TELECHARGEMENT,
    MODE_SUPPRESSION
} mode_client;

/** Configuration issue de la ligne de commande. */
typedef struct {
    char *hote;
    uint16_t port;
    char *mot_de_passe;
    char *source;
    mode_client mode;
    char **cibles; /**< éléments distants pour -d / -r */
    int nb_cibles;
} config_client;

/** Élément d'un listing distant. */
typedef struct {
    char *nom;
    bool est_dossier;
    uint64_t taille;
    uint32_t mode;
} element_distant;

int client_connecter(const config_client *cfg);
int client_envoyer(int fd, const char *chemin, bool compresser, rappel_progression rappel,
                   void *donnees_utilisateur);
int client_telecharger(int fd, const char *distant, const char *dossier_local,
                       rappel_progression rappel, void *donnees_utilisateur);
int client_supprimer(int fd, const char *distant);
int client_lister(int fd, const char *distant, element_distant **elements, size_t *nombre);
void client_liberer_liste(element_distant *elements, size_t nombre);
void client_deconnecter(int fd);

#endif

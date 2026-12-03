/**
 * @file serveur.h
 * @brief Serveur FTP (responsable : à attribuer, Louis ou Antoine).
 */
#ifndef SERVEUR_H
#define SERVEUR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Configuration issue de la ligne de commande. */
typedef struct {
    uint16_t port;
    char *mot_de_passe;
    char *racine; /**< chemin absolu résolu par realpath() */
    bool multi;
} config_serveur;

/** Boucle principale : accept, puis traitement mono ou multi (fork). */
int serveur_lancer(const config_serveur *cfg);

/** Traite toutes les requêtes d'un client jusqu'à MSG_FIN_SESSION ou déconnexion. */
int serveur_traiter_client(int fd, const config_serveur *cfg);

/** Vérifie le mot de passe reçu dans MSG_AUTH. Retourne 0 si correct. */
int serveur_verifier_mot_de_passe(const config_serveur *cfg, const char *recu, size_t len);

/**
 * Résout relatif dans racine et refuse toute sortie de la racine (../, liens).
 * @return 0 si sortie contient un chemin sûr, -1 sinon.
 */
int fichiers_resoudre_chemin(const char *racine, const char *relatif, char *sortie,
                             size_t taille_sortie);

/** Envoie le listing de chemin_absolu (N MSG_ELEMENT puis MSG_FIN_LISTE). */
int fichiers_lister(int fd, const char *chemin_absolu);

/** Supprime récursivement un fichier ou dossier. */
int fichiers_supprimer_recursif(const char *chemin_absolu);

#endif

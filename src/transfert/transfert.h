/**
 * @file transfert.h
 * @brief Envoi et réception de fichiers et dossiers par blocs (responsable : Antoine).
 */
#ifndef TRANSFERT_H
#define TRANSFERT_H

#include <stdbool.h>
#include <stdint.h>

/** Statistiques de progression, utilisées notamment par l'animation. */
typedef struct {
    uint64_t octets_faits; /**< octets utiles transférés */
    uint64_t octets_total; /**< total prévu */
    double duree_s;        /**< temps écoulé */
    double debit_octets_s; /**< débit mesuré en octets/s */
    bool compresse;        /**< transfert compressé (Sonic) ou brut (Mario) */
} stats_transfert;

/** Fonction appelée après chaque bloc. */
typedef void (*rappel_progression)(const stats_transfert *stats, void *donnees_utilisateur);

/** Taille totale (récursive) d'un fichier ou dossier, ou 0 en cas d'erreur. */
uint64_t transfert_taille_totale(const char *chemin);

/**
 * Envoie chemin (fichier ou dossier) : séquence ELEMENT / BLOC / FIN_ELEMENT
 * puis FIN_TRANSFERT. rappel peut être NULL.
 */
int transfert_envoyer_chemin(int fd, const char *chemin, bool compresser, rappel_progression rappel,
                             void *donnees_utilisateur);

/** Reçoit une séquence envoyée par transfert_envoyer_chemin et la recrée dans dossier_dest. */
int transfert_recevoir_chemin(int fd, const char *dossier_dest, rappel_progression rappel,
                              void *donnees_utilisateur);

#endif

/**
 * @file animation.c
 * @brief Animations Mario (brut) et Sonic (compressé) (à compléter par Mathias).
 */
#include <ncurses.h>
#include <stdio.h>

#include "client/interface.h"

#define DUREE_COLIS_S 1.0 
#define COLIS_MAX 10      

/**
 * @brief Calcule le nombre de colis à partir du débit et du temps de transport estimé.
 * @param stats statistiques du transfert en cours
 * @return un nombre de colis entre 1 et COLIS_MAX
 */
static int calculer_nb_colis(const stats_transfert *stats) {
    if (stats->debit_octets_s <= 0.0) {
        return 1;
    }
    double temps_estime = (double)stats->octets_total / stats->debit_octets_s;
    int nb = (int)(temps_estime / DUREE_COLIS_S) + 1;
    if (nb > COLIS_MAX) {
        nb = COLIS_MAX;
    }
    return nb;
}
/**
 * @brief Affiche une simple barre de progression quand ncurses n'est pas lancé (mode -u, -z, -d).
 * @param stats statistiques du transfert en cours
 * @param pourcent avancement de 0 à 100
 */
static void afficher_texte(const stats_transfert *stats, int pourcent) {
    int pleines = pourcent * 30 / 100;
    fprintf(stderr, "\r%s [", stats->compresse ? "Sonic" : "Mario");
    for (int i = 0; i < 30; i++) {
        fputc(i < pleines ? '#' : '.', stderr);
    }
    fprintf(stderr, "] %3d %%  %.0f Ko/s", pourcent, stats->debit_octets_s / 1024.0);
    if (pourcent >= 100) {
        fputc('\n', stderr);
    }
    fflush(stderr);
}
void animation_progression(const stats_transfert *stats, void *donnees_utilisateur) {
    (void)donnees_utilisateur;
    if (stats == NULL || stats->octets_total == 0) {
        return;
    }
    int pourcent = (int)(stats->octets_faits * 100 / stats->octets_total);
    (void)calculer_nb_colis(stats);
    afficher_texte(stats, pourcent);
}

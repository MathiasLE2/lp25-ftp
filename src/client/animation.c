/**
 * @file animation.c
 * @brief Animation des transferts : un renard porte les colis (envoi brut),
 *        un robot fait des allers-retours rapides (envoi compressé).
 *
 * Les personnages sont des dessins en « pixel art » : chaque ligne d'un sprite
 * est une chaîne où chaque lettre est une couleur ('.' = transparent).
 * Pour changer de personnage, il suffit de redessiner ces tableaux.
 */
#include <ncurses.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "client/interface.h"

#define DUREE_COLIS_S 1.0
#define COLIS_MAX 10

#define HAUTEUR_PERSO 10
#define LARGEUR_PERSO 10 // en pixels, un pixel = 2 colonnes du terminal
#define HAUTEUR_COLIS 2
#define LARGEUR_COLIS 4
#define INTERVALLE_IMAGE_S 0.04 // au plus 25 images par seconde
#define PAUSE_FIN_MS 700        // temps d'affichage de la scène finale
#ifndef RALENTI_DEMO_MS
#define RALENTI_DEMO_MS 0 // mettre par ex. 30 pour voir l'animation en local
#endif

/* ---------- Les dessins ---------- */

/* Renard livreur (envoi brut), 2 images pour faire bouger les pattes. */
static const char *renard[2][HAUTEUR_PERSO] = {
    {"O........O", "OO......OO", "OOOOOOOOOO", "OOKOOOOKOO", "OWWWOOWWWO", ".WWWKKWWW.",
     "..WWWWWW..", "..OOOOOO..", ".OOOOOOOO.", ".OO....OO."},
    {"O........O", "OO......OO", "OOOOOOOOOO", "OOKOOOOKOO", "OWWWOOWWWO", ".WWWKKWWW.",
     "..WWWWWW..", "..OOOOOO..", ".OOOOOOOO.", "...OO.OO.."}};

/* Robot éclair (envoi compressé). */
static const char *robot[2][HAUTEUR_PERSO] = {
    {"....YY....", "..BBBBBB..", ".BWWBBWWB.", ".BWKBBWKB.", ".BBBBBBBB.", "..BYYYYB..",
     "BBBBYBBBBB", "B.BBYYBB.B", "..BBBBBB..", "..B....B.."},
    {"....YY....", "..BBBBBB..", ".BWWBBWWB.", ".BWKBBWKB.", ".BBBBBBBB.", "..BYYYYB..",
     "BBBBYBBBBB", "B.BBYYBB.B", "..BBBBBB..", "...B..B..."}};

/* Un colis en carton avec son scotch. */
static const char *colis[HAUTEUR_COLIS] = {"MYYM", "MMMM"};

/* ---------- État de l'animation ---------- */

static bool ncurses_lance_ici = false; // ncurses démarré par l'animation (mode -u, -z, -d)
static bool scene_affichee = false;    // au moins une image a été dessinée
static double derniere_image_s = -1.0; // instant de la dernière image dessinée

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
 * @brief Affiche une simple barre de progression quand on ne peut pas dessiner
 *        (sortie qui n'est pas un terminal, ou terminal trop petit).
 * @param stats statistiques du transfert en cours
 * @param pourcent avancement de 0 à 100
 */
static void afficher_texte(const stats_transfert *stats, int pourcent) {
    int pleines = pourcent * 30 / 100;
    fprintf(stderr, "\r%s [", stats->compresse ? "Robot" : "Renard");
    for (int i = 0; i < 30; i++) {
        fputc(i < pleines ? '#' : '.', stderr);
    }
    fprintf(stderr, "] %3d %%  %.0f Ko/s", pourcent, stats->debit_octets_s / 1024.0);
    if (pourcent >= 100) {
        fputc('\n', stderr);
    }
    fflush(stderr);
}

/**
 * @brief Prépare les couleurs : une paire ncurses par lettre utilisée dans les dessins.
 */
static void preparer_couleurs(void) {
    static bool deja_fait = false;
    if (deja_fait || !has_colors()) {
        return;
    }
    deja_fait = true;
    start_color();
    // 256 couleurs : vrai orange et vrai marron, sinon on prend les plus proches
    short orange = COLORS >= 256 ? 208 : COLOR_RED;
    short marron = COLORS >= 256 ? 130 : COLOR_YELLOW;
    init_pair(1, COLOR_BLACK, orange);       // O
    init_pair(2, COLOR_BLACK, COLOR_WHITE);  // W
    init_pair(3, COLOR_WHITE, COLOR_BLACK);  // K
    init_pair(4, COLOR_BLACK, COLOR_BLUE);   // B
    init_pair(5, COLOR_BLACK, COLOR_YELLOW); // Y
    init_pair(6, COLOR_BLACK, marron);       // M
    init_pair(7, COLOR_YELLOW, COLOR_BLACK); // texte et traînée
}

/**
 * @brief Donne la paire de couleurs d'une lettre de dessin.
 * @param lettre lettre du sprite
 * @return numéro de paire, 0 si la lettre est inconnue
 */
static int couleur_de(char lettre) {
    switch (lettre) {
    case 'O':
        return 1;
    case 'W':
        return 2;
    case 'K':
        return 3;
    case 'B':
        return 4;
    case 'Y':
        return 5;
    case 'M':
        return 6;
    default:
        return 0;
    }
}

/**
 * @brief Dessine un sprite à l'écran, pixel par pixel.
 * @param dessin lignes du sprite
 * @param hauteur nombre de lignes
 * @param largeur nombre de pixels par ligne
 * @param y ligne de l'écran du coin haut gauche
 * @param x colonne de l'écran du coin haut gauche
 */
static void dessiner(const char *dessin[], int hauteur, int largeur, int y, int x) {
    for (int i = 0; i < hauteur; i++) {
        for (int j = 0; j < largeur; j++) {
            char lettre = dessin[i][j];
            if (lettre == '.') {
                continue; // transparent
            }
            if (has_colors()) {
                attron(COLOR_PAIR(couleur_de(lettre)));
                mvaddstr(y + i, x + 2 * j, "  "); // un pixel = 2 espaces colorés
                attroff(COLOR_PAIR(couleur_de(lettre)));
            } else {
                mvaddstr(y + i, x + 2 * j, "##");
            }
        }
    }
}

/**
 * @brief Dessine une pile de colis (5 par colonne) à partir du sol.
 * @param nombre nombre de colis
 * @param sol ligne du sol
 * @param x colonne de la pile
 */
static void dessiner_pile(int nombre, int sol, int x) {
    for (int k = 0; k < nombre; k++) {
        int colonne = k / 5;
        int etage = k % 5;
        dessiner(colis, HAUTEUR_COLIS, LARGEUR_COLIS, sol - HAUTEUR_COLIS * (etage + 1),
                 x + colonne * (2 * LARGEUR_COLIS + 1));
    }
}

/**
 * @brief Démarre ncurses si personne ne l'a fait (mode ligne de commande).
 * @return true si on peut dessiner, false s'il faut utiliser la barre de texte
 */
static bool preparer_ecran(void) {
    if (stdscr == NULL) { // ncurses pas encore lancé
        if (!isatty(STDOUT_FILENO)) {
            return false;
        }
        initscr();
        noecho();
        curs_set(0);
        ncurses_lance_ici = true;
    }
    preparer_couleurs();
    // le sol est en ligne 15 et les piles prennent 20 colonnes de chaque côté
    return LINES >= 17 && COLS >= 70;
}

/**
 * @brief Dessine une image complète de la scène.
 * @param stats statistiques du transfert en cours
 * @param avancement avancement de 0.0 à 1.0
 */
static void dessiner_scene(const stats_transfert *stats, double avancement) {
    int nb = calculer_nb_colis(stats);
    double colis_faits = avancement * nb; // ex. 2.4 = 2 colis livrés, le 3e est à 40 %
    int livres = (int)colis_faits;
    if (livres > nb) {
        livres = nb;
    }
    double trajet = colis_faits - livres; // avancement du colis en cours, de 0.0 à 1.0

    int sol = 15;
    int x_a = 2;                                       // pile de départ
    int x_b = COLS - 2 * (2 * LARGEUR_COLIS + 1) - 2;  // pile d'arrivée
    int x_min = x_a + 2 * (2 * LARGEUR_COLIS + 1) + 1; // le personnage part d'ici
    int x_max = x_b - 2 * LARGEUR_PERSO - 1;           // et arrive là
    int image = (int)(stats->duree_s * 8) % 2;         // pattes qui alternent
    bool porte_un_colis = livres < nb;

    // Robot : aller avec le colis (première moitié), retour à vide (seconde moitié)
    double position = trajet;
    if (stats->compresse) {
        if (trajet < 0.5) {
            position = trajet * 2;
        } else {
            position = (1.0 - trajet) * 2;
            porte_un_colis = false;
        }
    }
    int x = x_min + (int)(position * (x_max - x_min));
    int y = sol - HAUTEUR_PERSO;

    // le robot a déjà posé son colis en B pendant le retour
    int arrives = livres;
    if (stats->compresse && livres < nb && trajet >= 0.5) {
        arrives++;
    }
    int restants = nb - arrives - (porte_un_colis ? 1 : 0);

    erase();
    attron(COLOR_PAIR(7) | A_BOLD);
    mvprintw(0, 0, "%s  %3d %%   %.1f Mo/s   colis %d/%d",
             stats->compresse ? "Envoi compresse : le robot eclair"
                              : "Envoi brut : le renard livreur",
             (int)(avancement * 100), stats->debit_octets_s / (1024.0 * 1024.0), arrives, nb);
    attroff(COLOR_PAIR(7) | A_BOLD);

    mvprintw(sol + 1, x_a, "A (source)");
    mvprintw(sol + 1, x_b, "B (destination)");
    mvhline(sol, 0, '=', COLS);

    dessiner_pile(restants, sol, x_a);
    dessiner_pile(arrives, sol, x_b);

    if (stats->compresse && livres < nb) {
        const char *traine = (trajet < 0.5) ? ">>>>" : "<<<<";
        int x_traine = (trajet < 0.5) ? x - 5 : x + 2 * LARGEUR_PERSO + 1;
        attron(COLOR_PAIR(7) | A_BOLD);
        mvprintw(y + 5, x_traine, "%s", traine);
        attroff(COLOR_PAIR(7) | A_BOLD);
    }
    if (stats->compresse) {
        dessiner(robot[image], HAUTEUR_PERSO, LARGEUR_PERSO, y, x);
    } else {
        dessiner(renard[image], HAUTEUR_PERSO, LARGEUR_PERSO, y, x);
    }
    if (porte_un_colis) { // le colis est tenu au-dessus de la tête
        dessiner(colis, HAUTEUR_COLIS, LARGEUR_COLIS, y - HAUTEUR_COLIS, x + 6);
    }
    refresh();
}

/**
 * @brief Fonction appelée par le module transfert après chaque bloc.
 * @param stats statistiques du transfert en cours
 * @param donnees_utilisateur inutilisé
 */
void animation_progression(const stats_transfert *stats, void *donnees_utilisateur) {
    (void)donnees_utilisateur;
    if (stats == NULL || stats->octets_total == 0) {
        return;
    }
    double avancement = (double)stats->octets_faits / (double)stats->octets_total;
    if (avancement > 1.0) {
        avancement = 1.0;
    }

    if (!preparer_ecran()) {
        afficher_texte(stats, (int)(avancement * 100));
        return;
    }

    // la durée repart de 0 à chaque transfert : on remet le chronomètre à zéro
    if (stats->duree_s < derniere_image_s) {
        derniere_image_s = -1.0;
    }
    // on ne redessine pas à chaque bloc, sinon l'affichage ralentirait le transfert
    if (avancement < 1.0 && stats->duree_s - derniere_image_s < INTERVALLE_IMAGE_S) {
        return;
    }
    derniere_image_s = stats->duree_s;
    dessiner_scene(stats, avancement);
    scene_affichee = true;
    if (RALENTI_DEMO_MS > 0) {
        napms(RALENTI_DEMO_MS);
    }
}

/**
 * @brief À appeler après un transfert : laisse voir la scène finale,
 *        puis rend le terminal si c'est l'animation qui avait lancé ncurses.
 */
void animation_terminer(void) {
    if (scene_affichee) {
        napms(PAUSE_FIN_MS);
    }
    if (ncurses_lance_ici) {
        endwin();
        ncurses_lance_ici = false;
    }
    scene_affichee = false;
    derniere_image_s = -1.0;
}

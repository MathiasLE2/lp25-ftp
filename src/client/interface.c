/**
 * @file interface.c
 * @brief Menu interactif ncurses à deux panneaux : fichiers locaux et fichiers du serveur (Mathias).
 */
#include <dirent.h>
#include <ncurses.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "client/interface.h"

#define MAX_ELEMENTS 256
#define TAILLE_NOM 256
#define TAILLE_CHEMIN 1024

/** Un panneau : une liste de noms, avec le curseur et la sélection. */
typedef struct {
    char noms[MAX_ELEMENTS][TAILLE_NOM];
    bool est_dossier[MAX_ELEMENTS];
    bool selectionne[MAX_ELEMENTS];
    int nombre;
    int curseur;
} panneau;

static panneau local;
static panneau serveur;
static char dossier_serveur[TAILLE_CHEMIN] = ""; /* "" = racine du serveur */
static char message[TAILLE_CHEMIN] = "";          /* ligne d'information en bas */

/** Vide un panneau avant de le remplir. */
static void vider_panneau(panneau *p) {
    p->nombre = 0;
    p->curseur = 0;
    for (int i = 0; i < MAX_ELEMENTS; i++) {
        p->selectionne[i] = false;
    }
}

/** Remplit le panneau local avec le contenu du dossier courant (opendir / readdir). */
static void lire_dossier_local(void) {
    vider_panneau(&local);
    DIR *dossier = opendir(".");
    if (dossier == NULL) {
        return;
    }
    struct dirent *entree;
    while ((entree = readdir(dossier)) != NULL && local.nombre < MAX_ELEMENTS) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        int i = local.nombre;
        strncpy(local.noms[i], entree->d_name, TAILLE_NOM - 1);
        local.noms[i][TAILLE_NOM - 1] = '\0';
        struct stat infos;
        local.est_dossier[i] = (stat(entree->d_name, &infos) == 0 && S_ISDIR(infos.st_mode));
        local.nombre++;
    }
    closedir(dossier);
}

/** Remplit le panneau serveur avec client_lister. */
static void lire_dossier_serveur(int fd) {
    vider_panneau(&serveur);
    element_distant *liste = NULL;
    size_t nb = 0;
    if (client_lister(fd, dossier_serveur, &liste, &nb) != 0) {
        snprintf(message, sizeof(message), "Impossible de lister le serveur");
        return;
    }
    for (size_t i = 0; i < nb && serveur.nombre < MAX_ELEMENTS; i++) {
        int j = serveur.nombre;
        strncpy(serveur.noms[j], liste[i].nom != NULL ? liste[i].nom : "?", TAILLE_NOM - 1);
        serveur.noms[j][TAILLE_NOM - 1] = '\0';
        serveur.est_dossier[j] = liste[i].est_dossier;
        serveur.nombre++;
    }
    client_liberer_liste(liste, nb);
}

/**
 * Construit le chemin complet d'un élément du serveur : "dossier/nom" ou "nom" à la racine.
 * Retourne 0, ou -1 si le chemin est trop long.
 */
static int chemin_serveur(const char *nom, char *resultat) {
    int n;
    if (dossier_serveur[0] == '\0') {
        n = snprintf(resultat, TAILLE_CHEMIN, "%s", nom);
    } else {
        n = snprintf(resultat, TAILLE_CHEMIN, "%s/%s", dossier_serveur, nom);
    }
    if (n < 0 || n >= TAILLE_CHEMIN) {
        return -1;
    }
    return 0;
}

/** Dessine un panneau dans la colonne x, de largeur largeur. */
static void afficher_panneau(const panneau *p, const char *titre, int x, int largeur, bool actif) {
    int hauteur = LINES - 4; /* lignes disponibles pour la liste */
    int debut = 0;           /* premier élément affiché (défilement) */
    if (p->curseur >= hauteur) {
        debut = p->curseur - hauteur + 1;
    }

    if (actif) {
        attron(A_BOLD);
    }
    mvprintw(0, x, "%.*s", largeur - 1, titre);
    attroff(A_BOLD);

    for (int ligne = 0; ligne < hauteur && debut + ligne < p->nombre; ligne++) {
        int i = debut + ligne;
        if (actif && i == p->curseur) {
            attron(A_REVERSE);
        }
        mvprintw(ligne + 2, x, "%s %.*s%s", p->selectionne[i] ? "[x]" : "[ ]", largeur - 6,
                 p->noms[i], p->est_dossier[i] ? "/" : "");
        attroff(A_REVERSE);
    }
}

/** Dessine tout l'écran. */
static void afficher_tout(bool gauche_active) {
    int moitie = COLS / 2;
    char titre_serveur[TAILLE_CHEMIN + 16];
    snprintf(titre_serveur, sizeof(titre_serveur), "SERVEUR : /%s", dossier_serveur);

    clear();
    afficher_panneau(&local, "LOCAL", 0, moitie, gauche_active);
    afficher_panneau(&serveur, titre_serveur, moitie, COLS - moitie, !gauche_active);
    mvprintw(LINES - 2, 0, "%.*s", COLS - 1, message);
    mvprintw(LINES - 1, 0, "%.*s", COLS - 1,
             "Tab:panneau Espace:choisir Entree:ouvrir Retour:remonter "
             "u:envoyer z:envoyer compresse d:telecharger r:supprimer q:quitter");
    refresh();
}

/** Indique si au moins un élément est sélectionné dans le panneau. */
static bool a_une_selection(const panneau *p) {
    for (int i = 0; i < p->nombre; i++) {
        if (p->selectionne[i]) {
            return true;
        }
    }
    return false;
}

/**
 * Lance une action ('u', 'z', 'd' ou 'r') sur les éléments sélectionnés,
 * ou sur l'élément sous le curseur s'il n'y a pas de sélection.
 */
static void lancer_action(int fd, int touche) {
    panneau *p = (touche == 'u' || touche == 'z') ? &local : &serveur;
    bool selection = a_une_selection(p);
    int reussis = 0;
    int rates = 0;

    for (int i = 0; i < p->nombre; i++) {
        bool concerne = selection ? p->selectionne[i] : (i == p->curseur);
        if (!concerne) {
            continue;
        }
        char chemin[TAILLE_CHEMIN];
        int ret = -1;
        if (touche == 'u' || touche == 'z') {
            ret = client_envoyer(fd, p->noms[i], touche == 'z', animation_progression, NULL);
        } else {
            if (chemin_serveur(p->noms[i], chemin) != 0) {
                ret = -1;
            } else if (touche == 'd') {
                ret = client_telecharger(fd, chemin, ".", animation_progression, NULL);
            } else {
                ret = client_supprimer(fd, chemin);
            }
        }
        if (ret == 0) {
            reussis++;
        } else {
            rates++;
        }
    }

    if (touche != 'r') {
        animation_terminer(); // laisse voir la scène finale avant de réafficher le menu
    }
    snprintf(message, sizeof(message), "Termine : %d reussi(s), %d echec(s)", reussis, rates);
    lire_dossier_local();
    lire_dossier_serveur(fd);
}

/** Entre dans le dossier sous le curseur (Entrée). */
static void ouvrir_dossier(int fd, bool gauche_active) {
    panneau *p = gauche_active ? &local : &serveur;
    if (p->nombre == 0 || !p->est_dossier[p->curseur]) {
        return;
    }
    if (gauche_active) {
        if (chdir(p->noms[p->curseur]) == 0) {
            lire_dossier_local();
        }
    } else {
        char nouveau[TAILLE_CHEMIN];
        if (chemin_serveur(p->noms[p->curseur], nouveau) == 0) {
            strcpy(dossier_serveur, nouveau);
            lire_dossier_serveur(fd);
        }
    }
}

/** Remonte au dossier parent (touche Retour arrière). */
static void remonter(int fd, bool gauche_active) {
    if (gauche_active) {
        if (chdir("..") == 0) {
            lire_dossier_local();
        }
    } else {
        char *slash = strrchr(dossier_serveur, '/');
        if (slash != NULL) {
            *slash = '\0';             /* "a/b" devient "a" */
        } else {
            dossier_serveur[0] = '\0'; /* "a" devient "" (la racine) */
        }
        lire_dossier_serveur(fd);
    }
}

int interface_lancer(int fd, const config_client *cfg) {
    (void)cfg;
    bool gauche_active = true;
    int touche = 0;

    lire_dossier_local();
    lire_dossier_serveur(fd);

    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    curs_set(0);

    while (touche != 'q') {
        afficher_tout(gauche_active);
        touche = getch();
        panneau *p = gauche_active ? &local : &serveur;

        if (touche == '\t') {
            gauche_active = !gauche_active;
        } else if (touche == KEY_UP && p->curseur > 0) {
            p->curseur--;
        } else if (touche == KEY_DOWN && p->curseur < p->nombre - 1) {
            p->curseur++;
        } else if (touche == ' ' && p->nombre > 0) {
            p->selectionne[p->curseur] = !p->selectionne[p->curseur];
        } else if (touche == '\n' || touche == KEY_ENTER) {
            ouvrir_dossier(fd, gauche_active);
        } else if (touche == KEY_BACKSPACE || touche == 127 || touche == 8) {
            remonter(fd, gauche_active);
        } else if (touche == 'u' || touche == 'z' || touche == 'd' || touche == 'r') {
            lancer_action(fd, touche);
        }
    }

    endwin();
    return 0;
}


#include <dirent.h>
#include <ncurses.h>
#include <string.h>

#include "client/interface.h"

#define MAX_ELEMENTS 256
#define TAILLE_NOM 256

static char noms_locaux[MAX_ELEMENTS][TAILLE_NOM];
static int nb_locaux = 0;

static void lire_dossier_local(void) {
    nb_locaux = 0;
    DIR *dossier = opendir(".");
    if (dossier == NULL) {
        return;
    }
    struct dirent *entree;
    while ((entree = readdir(dossier)) != NULL && nb_locaux < MAX_ELEMENTS) {
        if (strcmp(entree->d_name, ".") == 0) {
            continue;
        }
        strncpy(noms_locaux[nb_locaux], entree->d_name, TAILLE_NOM - 1);
        noms_locaux[nb_locaux][TAILLE_NOM - 1] = '\0';
        nb_locaux++;
    }
    closedir(dossier);
}
static void afficher_panneau_local(int curseur) {
    mvprintw(0, 0, "Fichiers locaux");
    for (int i = 0; i < nb_locaux && i < LINES - 3; i++) {
        if (i == curseur) {
            attron(A_REVERSE);
        }
        mvprintw(i + 2, 1, "%s", noms_locaux[i]);
        if (i == curseur) {
            attroff(A_REVERSE);
        }
    }
    mvprintw(LINES - 1, 0, "Fleches haut/bas : se deplacer    q : quitter");
}
int interface_lancer(int fd, const config_client *cfg) {
    (void)fd;     /*
    (void)cfg;
    int curseur = 0;   
    int touche = 0;   

    lire_dossier_local();

    initscr();          
    noecho();            
    cbreak();               
    keypad(stdscr, TRUE);   
    curs_set(0);           

    while (touche != 'q') {
        clear();
        afficher_panneau_local(curseur);
        refresh();         

        touche = getch();   
        if (touche == KEY_UP && curseur > 0) {
            curseur--;
        }
        if (touche == KEY_DOWN && curseur < nb_locaux - 1 && curseur < LINES - 4) {
            curseur++;
        }
    }

    endwin();   
    return 0;
}

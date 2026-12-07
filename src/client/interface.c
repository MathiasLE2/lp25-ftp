/**
 * @file interface.c
 * @brief Menu interactif ncurses (à compléter par Mathias).
 */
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

int interface_lancer(int fd, const config_client *cfg) {
    (void)fd;
    (void)cfg;
    initscr();
    printw("Menu interactif : a implementer (q pour quitter)");
    refresh();
    while (getch() != 'q') {
    }
    endwin();
    return 0;
}

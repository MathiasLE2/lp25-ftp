/**
 * @file interface.c
 * @brief Menu interactif ncurses (à compléter par Mathias).
 */
#include <ncurses.h>

#include "client/interface.h"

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

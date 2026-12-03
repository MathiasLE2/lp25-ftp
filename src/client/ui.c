/**
 * @file ui.c
 * @brief Menu interactif ncurses (à compléter par Arthur).
 */
#include <ncurses.h>

#include "client/ui.h"

int ui_run(int fd, const client_config *cfg) {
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

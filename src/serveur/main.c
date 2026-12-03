/**
 * @file main.c
 * @brief Point d'entrée du serveur : options getopt_long (à attribuer, Louis ou Antoine).
 */
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "commun/protocole.h"
#include "serveur/serveur.h"

static void afficher_aide(const char *programme) {
    printf("Usage : %s -p MOT_DE_PASSE -r RACINE [-P PORT] [-m]\n"
           "  -h, --help       affiche cette aide\n"
           "  -P, --port       port d'écoute (défaut %d)\n"
           "  -p, --password   mot de passe exigé des clients\n"
           "  -r, --root       répertoire racine servi\n"
           "  -m, --multi      autorise plusieurs connexions simultanées\n",
           programme, PORT_PAR_DEFAUT);
}

int main(int argc, char *argv[]) {
    config_serveur cfg = {
        .port = PORT_PAR_DEFAUT, .mot_de_passe = NULL, .racine = NULL, .multi = false};
    static struct option options_longues[] = {
        {"help", no_argument, NULL, 'h'},           {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'}, {"root", required_argument, NULL, 'r'},
        {"multi", no_argument, NULL, 'm'},          {NULL, 0, NULL, 0}};
    int opt;

    while ((opt = getopt_long(argc, argv, "hP:p:r:m", options_longues, NULL)) != -1) {
        switch (opt) {
        case 'h':
            afficher_aide(argv[0]);
            return EXIT_SUCCESS;
        case 'P':
            cfg.port = (uint16_t)atoi(optarg); /* TODO [serveur : Louis ou Antoine] : valider avec strtol */
            break;
        case 'p':
            cfg.mot_de_passe = optarg;
            break;
        case 'r':
            cfg.racine = optarg; /* TODO [serveur : Louis ou Antoine] : realpath() */
            break;
        case 'm':
            cfg.multi = true;
            break;
        default:
            afficher_aide(argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (cfg.mot_de_passe == NULL || cfg.racine == NULL) {
        afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }
    return serveur_lancer(&cfg) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

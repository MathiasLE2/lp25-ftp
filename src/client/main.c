/**
 * @file main.c
 * @brief Point d'entrée du client : options getopt_long et mode direct (Mathias).
 */
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "client/client.h"
#include "client/interface.h"
#include "commun/protocole.h"

static void afficher_aide(const char *programme) {
    printf("Usage : %s -s SERVEUR [-P PORT] [-p MOT_DE_PASSE] [-f SOURCE] "
           "[-u | -z | -d | -r | -i] [ELEMENTS_DISTANTS...]\n"
           "  -h, --help         affiche cette aide\n"
           "  -s, --server       adresse IP ou nom DNS du serveur\n"
           "  -P, --port         port TCP (défaut %d)\n"
           "  -p, --password     mot de passe (demandé si absent)\n"
           "  -f, --source       fichier ou dossier source / destination\n"
           "  -u, --upload       envoi brut\n"
           "  -z, --compress     envoi compressé\n"
           "  -d, --download     téléchargement\n"
           "  -r, --remove       suppression\n"
           "  -i, --interactive  menu ncurses (par défaut)\n",
           programme, PORT_PAR_DEFAUT);
}

int main(int argc, char *argv[]) {
    config_client cfg = {.hote = NULL,
                         .port = PORT_PAR_DEFAUT,
                         .mot_de_passe = NULL,
                         .source = NULL,
                         .mode = MODE_INTERACTIF,
                         .cibles = NULL,
                         .nb_cibles = 0};
    static struct option options_longues[] = {{"help", no_argument, NULL, 'h'},
                                              {"server", required_argument, NULL, 's'},
                                              {"port", required_argument, NULL, 'P'},
                                              {"password", required_argument, NULL, 'p'},
                                              {"source", required_argument, NULL, 'f'},
                                              {"upload", no_argument, NULL, 'u'},
                                              {"compress", no_argument, NULL, 'z'},
                                              {"download", no_argument, NULL, 'd'},
                                              {"remove", no_argument, NULL, 'r'},
                                              {"interactive", no_argument, NULL, 'i'},
                                              {NULL, 0, NULL, 0}};
    int opt;

    while ((opt = getopt_long(argc, argv, "hs:P:p:f:uzdri", options_longues, NULL)) != -1) {
        switch (opt) {
        case 'h':
            afficher_aide(argv[0]);
            return EXIT_SUCCESS;
        case 's':
            cfg.hote = optarg;
            break;
        case 'P':
            cfg.port = (uint16_t)atoi(optarg); /* TODO [Mathias] : valider avec strtol */
            break;
        case 'p':
            cfg.mot_de_passe = optarg;
            break;
        case 'f':
            cfg.source = optarg;
            break;
        case 'u':
            cfg.mode = MODE_ENVOI;
            break;
        case 'z':
            cfg.mode = MODE_ENVOI_COMPRESSE;
            break;
        case 'd':
            cfg.mode = MODE_TELECHARGEMENT;
            break;
        case 'r':
            cfg.mode = MODE_SUPPRESSION;
            break;
        case 'i':
            cfg.mode = MODE_INTERACTIF;
            break;
        default:
            afficher_aide(argv[0]);
            return EXIT_FAILURE;
        }
    }
    cfg.cibles = &argv[optind];
    cfg.nb_cibles = argc - optind;

    if (cfg.hote == NULL) {
        afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }
    /* TODO [Mathias] : demander le mot de passe sans écho si absent (termios) */

    int fd = client_connecter(&cfg);
    if (fd < 0) {
        fprintf(stderr, "Connexion impossible à %s:%u\n", cfg.hote, cfg.port);
        return EXIT_FAILURE;
    }
    int ret = 0;
    switch (cfg.mode) {
    case MODE_ENVOI:
    case MODE_ENVOI_COMPRESSE:
        ret = client_envoyer(fd, cfg.source, cfg.mode == MODE_ENVOI_COMPRESSE,
                             animation_progression, NULL);
        break;
    case MODE_TELECHARGEMENT:
        for (int i=0; i<cfg.nb_cibles && ret==0; ++i) {
            ret = client_telecharger(fd, cfg.cibles[i], cfg.source, animation_progression, NULL);
        }
        break;
    case MODE_SUPPRESSION:
        for (int i=0; i<cfg.nb_cibles && ret==0; ++i) {
            ret = client_supprimer(fd, cfg.cibles[i]);
        }
        break;
    case MODE_INTERACTIF:
        ret = interface_lancer(fd, &cfg);
        break;
    }
    client_deconnecter(fd);
    return ret == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

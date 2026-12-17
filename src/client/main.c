/**
 * @file main.c
 * @brief Point d'entrée du client : options getopt_long et mode direct (Mathias).
 */
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "client/client.h"
#include "client/interface.h"
#include "commun/protocole.h"

/**
 * @brief Affiche l'aide du programme.
 * @param programme nom du programme (argv[0])
 */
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

/**
 * @brief Convertit un texte en numéro de port.
 * @param texte texte à convertir
 * @param port reçoit le port si le texte est valide
 * @return 0 si le port est valide (1 à 65535), -1 sinon
 */
static int lire_port(const char *texte, uint16_t *port) {
    if (texte == NULL || port == NULL) {
        return -1;
    }
    char *fin = NULL;
    errno = 0;
    long valeur = strtol(texte, &fin, 10);
    // fin == texte : aucun chiffre ; *fin != '\0' : lettres après le nombre
    if (errno != 0 || fin == texte || *fin != '\0') {
        return -1;
    }
    if (valeur < 1 || valeur > 65535) {
        return -1;
    }
    *port = (uint16_t)valeur;
    return 0;
}

/**
 * @brief Demande le mot de passe au clavier sans l'afficher.
 * @param tampon reçoit le mot de passe (sans le retour à la ligne)
 * @param taille taille du tampon en octets
 * @return 0 si un mot de passe a été lu, -1 sinon
 */
static int demander_mot_de_passe(char *tampon, size_t taille) {
    if (tampon == NULL || taille == 0) {
        return -1;
    }
    struct termios ancien;
    struct termios sans_echo;
    // tcgetattr échoue si l'entrée n'est pas un terminal (ex. : echo mdp | client_ftp)
    int est_terminal = (tcgetattr(STDIN_FILENO, &ancien) == 0);

    printf("Mot de passe : ");
    fflush(stdout);
    if (est_terminal) {
        sans_echo = ancien;
        sans_echo.c_lflag &= ~ECHO; // on enlève l'écho : les touches ne s'affichent plus
        tcsetattr(STDIN_FILENO, TCSANOW, &sans_echo);
    }
    char *lu = fgets(tampon, (int)taille, stdin);
    if (est_terminal) {
        tcsetattr(STDIN_FILENO, TCSANOW, &ancien); // on remet le terminal comme avant
        printf("\n");
    }
    if (lu == NULL) {
        return -1;
    }
    tampon[strcspn(tampon, "\n")] = '\0'; // enlève le '\n' laissé par fgets
    return 0;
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
    char mot_de_passe[256];
    int nb_actions = 0; // nombre d'options parmi -u -z -d -r -i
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
            if (lire_port(optarg, &cfg.port) != 0) {
                fprintf(stderr, "Port invalide : %s\n", optarg);
                return EXIT_FAILURE;
            }
            break;
        case 'p':
            cfg.mot_de_passe = optarg;
            break;
        case 'f':
            cfg.source = optarg;
            break;
        case 'u':
            cfg.mode = MODE_ENVOI;
            nb_actions++;
            break;
        case 'z':
            cfg.mode = MODE_ENVOI_COMPRESSE;
            nb_actions++;
            break;
        case 'd':
            cfg.mode = MODE_TELECHARGEMENT;
            nb_actions++;
            break;
        case 'r':
            cfg.mode = MODE_SUPPRESSION;
            nb_actions++;
            break;
        case 'i':
            cfg.mode = MODE_INTERACTIF;
            nb_actions++;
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
    if (nb_actions > 1) {
        fprintf(stderr, "Une seule action à la fois parmi -u, -z, -d, -r et -i\n");
        afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }
    if ((cfg.mode == MODE_ENVOI || cfg.mode == MODE_ENVOI_COMPRESSE) && cfg.source == NULL) {
        fprintf(stderr, "L'envoi demande un fichier ou dossier avec -f\n");
        return EXIT_FAILURE;
    }
    if ((cfg.mode == MODE_TELECHARGEMENT || cfg.mode == MODE_SUPPRESSION) && cfg.nb_cibles == 0) {
        fprintf(stderr, "Indiquez au moins un élément distant\n");
        return EXIT_FAILURE;
    }
    if (cfg.mot_de_passe == NULL) {
        if (demander_mot_de_passe(mot_de_passe, sizeof(mot_de_passe)) != 0) {
            fprintf(stderr, "Mot de passe non lu\n");
            return EXIT_FAILURE;
        }
        cfg.mot_de_passe = mot_de_passe;
    }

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
        animation_terminer();
        break;
    case MODE_TELECHARGEMENT:
        for (int i = 0; i < cfg.nb_cibles && ret == 0; ++i) {
            ret = client_telecharger(fd, cfg.cibles[i], cfg.source, animation_progression, NULL);
        }
        animation_terminer();
        break;
    case MODE_SUPPRESSION:
        for (int i = 0; i < cfg.nb_cibles && ret == 0; ++i) {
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

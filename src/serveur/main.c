/**
 * @file main.c
 * @brief Point d'entrée du serveur : lecture des options.
 */
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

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

int main(int argc, char *argv[]) {
    config_serveur cfg = {
        .port = PORT_PAR_DEFAUT, .mot_de_passe = NULL, .racine = NULL, .multi = false};
    static struct option options_longues[] = {
        {"help", no_argument, NULL, 'h'},           {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'}, {"root", required_argument, NULL, 'r'},
        {"multi", no_argument, NULL, 'm'},          {NULL, 0, NULL, 0}};
    const char *racine_demandee = NULL;
    int opt;

    while ((opt = getopt_long(argc, argv, "hP:p:r:m", options_longues, NULL)) != -1) {
        switch (opt) {
        case 'h':
            afficher_aide(argv[0]);
            return EXIT_SUCCESS;
        case 'P':
            if (lire_port(optarg, &cfg.port) != 0) {
                fprintf(stderr, "Port invalide : %s\n", optarg);
                return EXIT_FAILURE;
            }
            break;
        case 'p':
            cfg.mot_de_passe = optarg;
            break;
        case 'r':
            racine_demandee = optarg;
            break;
        case 'm':
            cfg.multi = true;
            break;
        default:
            afficher_aide(argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (cfg.mot_de_passe == NULL || racine_demandee == NULL) {
        afficher_aide(argv[0]);
        return EXIT_FAILURE;
    }

    // chemin absolu de la racine, alloué par realpath : à libérer avec free
    cfg.racine = realpath(racine_demandee, NULL);
    if (cfg.racine == NULL) {
        perror(racine_demandee);
        return EXIT_FAILURE;
    }
    struct stat infos;
    if (stat(cfg.racine, &infos) != 0 || !S_ISDIR(infos.st_mode)) {
        fprintf(stderr, "%s n'est pas un dossier\n", cfg.racine);
        free(cfg.racine);
        return EXIT_FAILURE;
    }

    int resultat = serveur_lancer(&cfg);
    free(cfg.racine);
    return resultat == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

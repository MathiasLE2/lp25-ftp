/**
 * @file main.c
 * @brief Point d'entrée du serveur : options getopt_long (Louis).
 */
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "common/protocol.h"
#include "server/server.h"

static void print_usage(const char *prog) {
    printf("Usage : %s -p MOT_DE_PASSE -r RACINE [-P PORT] [-m]\n"
           "  -h, --help       affiche cette aide\n"
           "  -P, --port       port d'écoute (défaut %d)\n"
           "  -p, --password   mot de passe exigé des clients\n"
           "  -r, --root       répertoire racine servi\n"
           "  -m, --multi      autorise plusieurs connexions simultanées\n",
           prog, DEFAULT_PORT);
}

int main(int argc, char *argv[]) {
    server_config cfg = {.port = DEFAULT_PORT, .password = NULL, .root = NULL, .multi = false};
    static struct option long_opts[] = {
        {"help", no_argument, NULL, 'h'},     {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'}, {"root", required_argument, NULL, 'r'},
        {"multi", no_argument, NULL, 'm'},    {NULL, 0, NULL, 0}};
    int opt;

    while ((opt = getopt_long(argc, argv, "hP:p:r:m", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'h':
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        case 'P':
            cfg.port = (uint16_t)atoi(optarg); /* TODO : valider avec strtol */
            break;
        case 'p':
            cfg.password = optarg;
            break;
        case 'r':
            cfg.root = optarg; /* TODO : realpath() */
            break;
        case 'm':
            cfg.multi = true;
            break;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (cfg.password == NULL || cfg.root == NULL) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    return server_run(&cfg) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

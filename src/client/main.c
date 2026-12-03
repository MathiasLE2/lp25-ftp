/**
 * @file main.c
 * @brief Point d'entrée du client : options getopt_long et mode direct (Mathias).
 */
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "client/client.h"
#include "common/protocol.h"
#include "client/ui.h"

static void print_usage(const char *prog) {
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
           prog, DEFAULT_PORT);
}

int main(int argc, char *argv[]) {
    client_config cfg = {.host = NULL, .port = DEFAULT_PORT, .password = NULL,
                         .source = NULL, .mode = MODE_INTERACTIVE, .targets = NULL,
                         .target_count = 0};
    static struct option long_opts[] = {
        {"help", no_argument, NULL, 'h'},        {"server", required_argument, NULL, 's'},
        {"port", required_argument, NULL, 'P'},  {"password", required_argument, NULL, 'p'},
        {"source", required_argument, NULL, 'f'}, {"upload", no_argument, NULL, 'u'},
        {"compress", no_argument, NULL, 'z'},    {"download", no_argument, NULL, 'd'},
        {"remove", no_argument, NULL, 'r'},      {"interactive", no_argument, NULL, 'i'},
        {NULL, 0, NULL, 0}};
    int opt;

    while ((opt = getopt_long(argc, argv, "hs:P:p:f:uzdri", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'h':
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        case 's':
            cfg.host = optarg;
            break;
        case 'P':
            cfg.port = (uint16_t)atoi(optarg); /* TODO : valider avec strtol */
            break;
        case 'p':
            cfg.password = optarg;
            break;
        case 'f':
            cfg.source = optarg;
            break;
        case 'u':
            cfg.mode = MODE_UPLOAD;
            break;
        case 'z':
            cfg.mode = MODE_COMPRESS;
            break;
        case 'd':
            cfg.mode = MODE_DOWNLOAD;
            break;
        case 'r':
            cfg.mode = MODE_REMOVE;
            break;
        case 'i':
            cfg.mode = MODE_INTERACTIVE;
            break;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }
    cfg.targets = &argv[optind];
    cfg.target_count = argc - optind;

    if (cfg.host == NULL) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    /* TODO : demander le mot de passe sans écho si absent (termios) */

    int fd = client_connect(&cfg);
    if (fd < 0) {
        fprintf(stderr, "Connexion impossible à %s:%u\n", cfg.host, cfg.port);
        return EXIT_FAILURE;
    }
    int ret = 0;
    switch (cfg.mode) {
    case MODE_UPLOAD:
    case MODE_COMPRESS:
        ret = client_upload(fd, cfg.source, cfg.mode == MODE_COMPRESS, anim_progress, NULL);
        break;
    case MODE_DOWNLOAD:
        for (int i=0; i<cfg.target_count && ret==0; ++i) {
            ret = client_download(fd, cfg.targets[i], cfg.source, anim_progress, NULL);
        }
        break;
    case MODE_REMOVE:
        for (int i=0; i<cfg.target_count && ret==0; ++i) {
            ret = client_remove(fd, cfg.targets[i]);
        }
        break;
    case MODE_INTERACTIVE:
        ret = ui_run(fd, &cfg);
        break;
    }
    client_disconnect(fd);
    return ret == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

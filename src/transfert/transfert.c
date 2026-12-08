/**
 * @file transfert.c
 * @brief Implémentation de transfert.h (Arthur).
 *
 * Séquence envoyée : pour chaque élément un MSG_ELEMENT (info_element), puis
 * pour un fichier des MSG_BLOC et un MSG_FIN_ELEMENT. Le tout se termine par
 * MSG_FIN_TRANSFERT.
 *
 * Un MSG_BLOC compressé (DRAPEAU_COMPRESSE) a pour charge utile :
 * 4 octets (ordre réseau) = taille d'origine du bloc, puis les données zlib.
 */
#include "transfert/transfert.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <limits.h>

#include "commun/protocole.h"
#include "reseau/reseau.h"
#include "transfert/compression.h"

#define TAILLE_CHEMIN_COMPLET (2 * LONGUEUR_CHEMIN_MAX)
#define TAILLE_PREFIXE_BLOC 4

/** Suivi de la progression, partagé par l'envoi et la réception. */
typedef struct {
    stats_transfert stats;
    rappel_progression rappel;
    void *donnees_utilisateur;
    struct timespec debut;
} suivi_progression;

/** État d'un envoi en cours. */
typedef struct {
    int fd;
    bool compresser;
    suivi_progression suivi;
    uint8_t tampon[TAILLE_BLOC];
} contexte_envoi;

/** État d'une réception en cours. */
typedef struct {
    int fd;
    const char *dossier_dest;
    suivi_progression suivi;
    FILE *fichier;
    char chemin_fichier[TAILLE_CHEMIN_COMPLET];
    uint32_t mode_fichier;
    uint64_t octets_attendus;
    uint64_t octets_recus;
} contexte_reception;

/* ------------------------------------------------------------------ */
/* Utilitaires                                                         */
/* ------------------------------------------------------------------ */

/** Écrit une valeur 32 bits en ordre réseau. */
static void ecrire_u32(uint8_t *dst, uint32_t valeur) {
    dst[0] = (uint8_t)(valeur >> 24);
    dst[1] = (uint8_t)(valeur >> 16);
    dst[2] = (uint8_t)(valeur >> 8);
    dst[3] = (uint8_t)valeur;
}

/** Lit une valeur 32 bits en ordre réseau. */
static uint32_t lire_u32(const uint8_t *src) {
    return ((uint32_t)src[0] << 24) | ((uint32_t)src[1] << 16) | ((uint32_t)src[2] << 8) |
           (uint32_t)src[3];
}

/** Initialise le suivi (statistiques à zéro, chronomètre démarré). */
static void init_suivi(suivi_progression *suivi, bool compresse, uint64_t total,
                       rappel_progression rappel, void *donnees_utilisateur) {
    memset(suivi, 0, sizeof(*suivi));
    suivi->stats.compresse = compresse;
    suivi->stats.octets_total = total;
    suivi->rappel = rappel;
    suivi->donnees_utilisateur = donnees_utilisateur;
    clock_gettime(CLOCK_MONOTONIC, &suivi->debut);
}

/** Ajoute des octets utiles transférés, recalcule durée et débit, appelle le rappel. */
static void maj_progression(suivi_progression *suivi, uint64_t octets) {
    struct timespec maintenant;

    suivi->stats.octets_faits += octets;
    clock_gettime(CLOCK_MONOTONIC, &maintenant);
    suivi->stats.duree_s = (double)(maintenant.tv_sec - suivi->debut.tv_sec) +
                           (double)(maintenant.tv_nsec - suivi->debut.tv_nsec) / 1e9;
    if (suivi->stats.duree_s > 0.0) {
        suivi->stats.debit_octets_s = (double)suivi->stats.octets_faits / suivi->stats.duree_s;
    }
    if (suivi->rappel != NULL) {
        suivi->rappel(&suivi->stats, suivi->donnees_utilisateur);
    }
}

/**
 * @brief Vérifie qu'un chemin reçu est relatif et ne remonte pas dans l'arborescence.
 * @return 1 si le chemin est sûr, 0 sinon.
 */
static int chemin_est_sur(const char *chemin) {
    if (chemin == NULL || chemin[0] == '\0' || chemin[0] == '/') {
        return 0;
    }

    const char *debut = chemin;
    while (*debut != '\0') {
        const char *fin = strchr(debut, '/');
        size_t longueur = (fin != NULL) ? (size_t)(fin - debut) : strlen(debut);
        if (longueur == 2 && debut[0] == '.' && debut[1] == '.') {
            return 0;
        }
        if (fin == NULL) {
            break;
        }
        debut = fin + 1;
    }
    return 1;
}

/** Crée un dossier. Retourne 0 si créé ou déjà existant (et bien un dossier), -1 sinon. */
static int creer_dossier(const char *chemin, mode_t mode) {
    struct stat st;

    if (mkdir(chemin, mode) == 0) {
        return 0;
    }
    if (errno == EEXIST && stat(chemin, &st) == 0 && S_ISDIR(st.st_mode)) {
        return 0;
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* Taille totale                                                       */
/* ------------------------------------------------------------------ */

uint64_t transfert_taille_totale(const char *chemin) {
    struct stat st;

    if (chemin == NULL || lstat(chemin, &st) != 0) {
        return 0;
    }
    if (S_ISREG(st.st_mode)) {
        return (uint64_t)st.st_size;
    }
    if (!S_ISDIR(st.st_mode)) {
        return 0; /* liens symboliques et fichiers spéciaux ignorés */
    }

    DIR *dossier = opendir(chemin);
    if (dossier == NULL) {
        return 0;
    }

    uint64_t total = 0;
    char sous_chemin[LONGUEUR_CHEMIN_MAX];
    struct dirent *entree;
    while ((entree = readdir(dossier)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        int ecrit = snprintf(sous_chemin, sizeof(sous_chemin), "%s/%s", chemin, entree->d_name);
        if (ecrit < 0 || (size_t)ecrit >= sizeof(sous_chemin)) {
            continue; /* chemin trop long : ignoré */
        }
        total += transfert_taille_totale(sous_chemin);
    }
    closedir(dossier);
    return total;
}

/* ------------------------------------------------------------------ */
/* Envoi                                                               */
/* ------------------------------------------------------------------ */

/** Envoie un MSG_ELEMENT décrivant un fichier ou un dossier. */
static int envoyer_info(int fd, type_element type, mode_t mode, uint64_t taille,
                        const char *chemin_relatif) {
    static info_element info; /* statique : structure volumineuse (4 Ko) */
    uint8_t tampon[TAILLE_FIXE_ELEMENT + LONGUEUR_CHEMIN_MAX];
    size_t longueur_chemin = strlen(chemin_relatif);

    if (longueur_chemin >= LONGUEUR_CHEMIN_MAX) {
        return -1;
    }
    memset(&info, 0, sizeof(info));
    info.type = type;
    info.mode = (uint32_t)(mode & 0777);
    info.taille = taille;
    memcpy(info.chemin, chemin_relatif, longueur_chemin + 1);

    int octets = protocole_encoder_info(&info, tampon, sizeof(tampon));
    if (octets < 0) {
        return -1;
    }
    return reseau_envoyer_message(fd, MSG_ELEMENT, 0, tampon, (uint32_t)octets);
}

/** Envoie un bloc, compressé si demandé et si la compression est utile. */
static int envoyer_bloc(contexte_envoi *ctx, const uint8_t *donnees, uint32_t longueur) {
    if (ctx->compresser) {
        uint8_t *compresse = NULL;
        uint32_t longueur_compresse = 0;

        if (compresser_bloc(donnees, longueur, &compresse, &longueur_compresse) == 0) {
            if (longueur_compresse + TAILLE_PREFIXE_BLOC < longueur) {
                uint8_t *charge = malloc(TAILLE_PREFIXE_BLOC + (size_t)longueur_compresse);
                if (charge == NULL) {
                    free(compresse);
                    return -1;
                }
                ecrire_u32(charge, longueur);
                memcpy(charge + TAILLE_PREFIXE_BLOC, compresse, longueur_compresse);
                free(compresse);
                int retour = reseau_envoyer_message(ctx->fd, MSG_BLOC, DRAPEAU_COMPRESSE, charge,
                                                    TAILLE_PREFIXE_BLOC + longueur_compresse);
                free(charge);
                return retour;
            }
            free(compresse); /* pas de gain : on enverra le bloc brut */
        }
    }
    return reseau_envoyer_message(ctx->fd, MSG_BLOC, 0, donnees, longueur);
}

/** Envoie un fichier régulier : MSG_ELEMENT, MSG_BLOC..., MSG_FIN_ELEMENT. */
static int envoyer_fichier(contexte_envoi *ctx, const char *chemin_reel,
                           const char *chemin_relatif, const struct stat *st) {
    uint64_t taille = (uint64_t)st->st_size;

    if (envoyer_info(ctx->fd, ELEMENT_FICHIER, st->st_mode, taille, chemin_relatif) != 0) {
        return -1;
    }

    FILE *fichier = fopen(chemin_reel, "rb");
    if (fichier == NULL) {
        return -1;
    }

    int retour = 0;
    uint64_t restant = taille;
    while (restant > 0) {
        size_t demande = (restant < TAILLE_BLOC) ? (size_t)restant : TAILLE_BLOC;
        size_t lu = fread(ctx->tampon, 1, demande, fichier);
        if (lu == 0) {
            retour = -1; /* erreur de lecture ou fichier tronqué pendant l'envoi */
            break;
        }
        if (envoyer_bloc(ctx, ctx->tampon, (uint32_t)lu) != 0) {
            retour = -1;
            break;
        }
        restant -= lu;
        maj_progression(&ctx->suivi, lu);
    }
    fclose(fichier);

    if (retour != 0) {
        return -1;
    }
    return reseau_envoyer_message(ctx->fd, MSG_FIN_ELEMENT, 0, NULL, 0);
}

/** Envoie récursivement un fichier ou un dossier. */
static int envoyer_element(contexte_envoi *ctx, const char *chemin_reel,
                           const char *chemin_relatif) {
    struct stat st;

    if (lstat(chemin_reel, &st) != 0) {
        return -1;
    }
    if (S_ISREG(st.st_mode)) {
        return envoyer_fichier(ctx, chemin_reel, chemin_relatif, &st);
    }
    if (!S_ISDIR(st.st_mode)) {
        return 0; /* liens symboliques et fichiers spéciaux ignorés */
    }

    if (envoyer_info(ctx->fd, ELEMENT_DOSSIER, st.st_mode, 0, chemin_relatif) != 0) {
        return -1;
    }

    DIR *dossier = opendir(chemin_reel);
    if (dossier == NULL) {
        return -1;
    }

    int retour = 0;
    char sous_reel[LONGUEUR_CHEMIN_MAX];
    char sous_relatif[LONGUEUR_CHEMIN_MAX];
    struct dirent *entree;
    while (retour == 0 && (entree = readdir(dossier)) != NULL) {
        if (strcmp(entree->d_name, ".") == 0 || strcmp(entree->d_name, "..") == 0) {
            continue;
        }
        int a = snprintf(sous_reel, sizeof(sous_reel), "%s/%s", chemin_reel, entree->d_name);
        int b = snprintf(sous_relatif, sizeof(sous_relatif), "%s/%s", chemin_relatif,
                         entree->d_name);
        if (a < 0 || (size_t)a >= sizeof(sous_reel) || b < 0 ||
            (size_t)b >= sizeof(sous_relatif)) {
            retour = -1; /* chemin trop long */
            break;
        }
        retour = envoyer_element(ctx, sous_reel, sous_relatif);
    }
    closedir(dossier);
    return retour;
}

int transfert_envoyer_chemin(int fd, const char *chemin, bool compresser, rappel_progression rappel,
                             void *donnees_utilisateur) {
    if (fd < 0 || chemin == NULL || chemin[0] == '\0') {
        return -1;
    }

    /* Nom de l'élément racine : dernier composant du chemin résolu */
    char resolu[PATH_MAX];
    if (realpath(chemin, resolu) == NULL) {
        return -1;
    }
    const char *nom = strrchr(resolu, '/');
    nom = (nom != NULL) ? nom + 1 : resolu;
    if (nom[0] == '\0') {
        return -1; /* racine du système de fichiers : refusé */
    }

    contexte_envoi *ctx = calloc(1, sizeof(*ctx));
    if (ctx == NULL) {
        return -1;
    }
    ctx->fd = fd;
    ctx->compresser = compresser;
    init_suivi(&ctx->suivi, compresser, transfert_taille_totale(chemin), rappel,
               donnees_utilisateur);

    int retour = envoyer_element(ctx, chemin, nom);
    if (retour == 0) {
        retour = reseau_envoyer_message(fd, MSG_FIN_TRANSFERT, 0, NULL, 0);
    }
    free(ctx);
    return retour;
}

/* ------------------------------------------------------------------ */
/* Réception                                                           */
/* ------------------------------------------------------------------ */

/** Traite un MSG_ELEMENT : crée le dossier, ou ouvre le fichier à remplir. */
static int traiter_element(contexte_reception *ctx, const uint8_t *donnees, uint32_t longueur) {
    static info_element info; /* statique : structure volumineuse (4 Ko) */

    if (ctx->fichier != NULL || donnees == NULL) {
        return -1; /* un fichier précédent n'est pas terminé, ou message vide */
    }
    memset(&info, 0, sizeof(info));
    if (protocole_decoder_info(donnees, longueur, &info) < 0) {
        return -1;
    }
    info.chemin[LONGUEUR_CHEMIN_MAX - 1] = '\0';
    if (!chemin_est_sur(info.chemin)) {
        return -1;
    }

    char complet[TAILLE_CHEMIN_COMPLET];
    int ecrit = snprintf(complet, sizeof(complet), "%s/%s", ctx->dossier_dest, info.chemin);
    if (ecrit < 0 || (size_t)ecrit >= sizeof(complet)) {
        return -1;
    }

    if (info.type == ELEMENT_DOSSIER) {
        /* +0700 : on doit pouvoir écrire dans le dossier pendant la réception */
        return creer_dossier(complet, (mode_t)((info.mode & 0777) | 0700));
    }
    if (info.type != ELEMENT_FICHIER) {
        return -1;
    }

    ctx->fichier = fopen(complet, "wb");
    if (ctx->fichier == NULL) {
        return -1;
    }
    memcpy(ctx->chemin_fichier, complet, (size_t)ecrit + 1);
    ctx->mode_fichier = info.mode & 0777;
    ctx->octets_attendus = info.taille;
    ctx->octets_recus = 0;
    if (ctx->suivi.stats.octets_total < ctx->suivi.stats.octets_faits + info.taille) {
        ctx->suivi.stats.octets_total += info.taille; /* total connu au fil de l'eau */
    }
    return 0;
}

/** Traite un MSG_BLOC : décompresse si besoin puis écrit dans le fichier courant. */
static int traiter_bloc(contexte_reception *ctx, const entete_message *entete,
                        const uint8_t *donnees) {
    const uint8_t *utile = donnees;
    uint32_t longueur_utile = entete->longueur;
    uint8_t *decompresse = NULL;

    if (ctx->fichier == NULL || (donnees == NULL && entete->longueur > 0)) {
        return -1;
    }

    if (entete->drapeaux & DRAPEAU_COMPRESSE) {
        if (entete->longueur <= TAILLE_PREFIXE_BLOC) {
            return -1;
        }
        uint32_t longueur_brute = lire_u32(donnees);
        if (longueur_brute > TAILLE_BLOC) {
            return -1;
        }
        if (decompresser_bloc(donnees + TAILLE_PREFIXE_BLOC, entete->longueur - TAILLE_PREFIXE_BLOC,
                              longueur_brute, &decompresse) != 0) {
            return -1;
        }
        utile = decompresse;
        longueur_utile = longueur_brute;
        ctx->suivi.stats.compresse = true;
    }

    int retour = 0;
    if (longueur_utile > ctx->octets_attendus - ctx->octets_recus) {
        retour = -1; /* plus de données que prévu */
    } else if (longueur_utile > 0 && fwrite(utile, 1, longueur_utile, ctx->fichier) != longueur_utile) {
        retour = -1;
    } else {
        ctx->octets_recus += longueur_utile;
        maj_progression(&ctx->suivi, longueur_utile);
    }
    free(decompresse);
    return retour;
}

/** Traite un MSG_FIN_ELEMENT : ferme le fichier et applique ses droits. */
static int traiter_fin_element(contexte_reception *ctx) {
    if (ctx->fichier == NULL) {
        return -1;
    }
    int retour_fermeture = fclose(ctx->fichier);
    ctx->fichier = NULL;

    if (retour_fermeture != 0 || ctx->octets_recus != ctx->octets_attendus) {
        return -1;
    }
    return chmod(ctx->chemin_fichier, (mode_t)ctx->mode_fichier);
}

int transfert_recevoir_chemin(int fd, const char *dossier_dest, rappel_progression rappel,
                              void *donnees_utilisateur) {
    if (fd < 0 || dossier_dest == NULL || dossier_dest[0] == '\0') {
        return -1;
    }
    if (creer_dossier(dossier_dest, 0755) != 0) {
        return -1;
    }

    contexte_reception *ctx = calloc(1, sizeof(*ctx));
    if (ctx == NULL) {
        return -1;
    }
    ctx->fd = fd;
    ctx->dossier_dest = dossier_dest;
    init_suivi(&ctx->suivi, false, 0, rappel, donnees_utilisateur);

    int retour = -1;
    int continuer = 1;
    while (continuer) {
        entete_message entete;
        void *donnees = NULL;

        if (reseau_recevoir_message(fd, &entete, &donnees) != 0) {
            break; /* erreur réseau ou connexion fermée avant la fin */
        }

        int statut;
        switch (entete.type) {
        case MSG_ELEMENT:
            statut = traiter_element(ctx, donnees, entete.longueur);
            break;
        case MSG_BLOC:
            statut = traiter_bloc(ctx, &entete, donnees);
            break;
        case MSG_FIN_ELEMENT:
            statut = traiter_fin_element(ctx);
            break;
        case MSG_FIN_TRANSFERT:
            /* valide seulement si aucun fichier n'est resté ouvert */
            retour = (ctx->fichier == NULL) ? 0 : -1;
            statut = 1;
            break;
        default: /* MSG_ERREUR ou message inattendu */
            statut = -1;
            break;
        }
        free(donnees);

        if (statut != 0) {
            continuer = 0;
        }
    }

    if (ctx->fichier != NULL) {
        fclose(ctx->fichier);
    }
    free(ctx);
    return retour;
}

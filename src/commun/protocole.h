/**
 * @file protocole.h
 * @brief Protocole applicatif commun au client et au serveur (responsable : Poste 1).
 *
 * Chaque message = un en-tête de TAILLE_ENTETE octets puis longueur octets de
 * charge utile. Les structures ci-dessous sont la forme « en mémoire » ;
 * elles ne sont JAMAIS envoyées telles quelles : on passe par les fonctions
 * protocole_encoder_* / protocole_decoder_* qui écrivent chaque champ en ordre réseau.
 */
#ifndef PROTOCOLE_H
#define PROTOCOLE_H

#include <stddef.h>
#include <stdint.h>

#define PORT_PAR_DEFAUT 2121
#define TAILLE_BLOC (64 * 1024)
#define LONGUEUR_CHEMIN_MAX 4096
#define TAILLE_ENTETE 8        /**< taille de l'en-tête sur le fil */
#define TAILLE_FIXE_ELEMENT 17 /**< type(1) + mode(4) + taille(8) + longueur_chemin(4) */
#define TAILLE_DONNEES_MAX (TAILLE_BLOC + 1024) /**< au-delà : message refusé */

/** Drapeaux de l'en-tête. */
#define DRAPEAU_COMPRESSE 0x01

/** Types de messages (12). */
typedef enum {
    MSG_AUTH = 1,      /**< C -> S : mot de passe */
    MSG_OK,            /**< réponse positive */
    MSG_ERREUR,        /**< réponse négative : code (4 octets) + texte */
    MSG_LISTER,        /**< C -> S : chemin du dossier à lister */
    MSG_FIN_LISTE,     /**< S -> C : fin du listing (après N MSG_ELEMENT) */
    MSG_TELECHARGER,   /**< C -> S : chemin de l'élément à télécharger */
    MSG_SUPPRIMER,     /**< C -> S : chemin de l'élément à supprimer */
    MSG_ELEMENT,       /**< annonce d'un fichier ou dossier (info_element encodée) */
    MSG_BLOC,          /**< bloc de données (compressé si DRAPEAU_COMPRESSE) */
    MSG_FIN_ELEMENT,   /**< fin d'un fichier */
    MSG_FIN_TRANSFERT, /**< fin d'un envoi ou d'un téléchargement */
    MSG_FIN_SESSION    /**< fin de session */
} type_message;

/** Codes d'erreur transportés par MSG_ERREUR. */
typedef enum {
    ERR_AUCUNE = 0,
    ERR_AUTH,
    ERR_INTROUVABLE,
    ERR_PERMISSION,
    ERR_CHEMIN_INVALIDE,
    ERR_ENTREE_SORTIE,
    ERR_PROTOCOLE,
    ERR_OCCUPE
} code_erreur;

/** Type d'un élément du système de fichiers. */
typedef enum { ELEMENT_FICHIER = 0, ELEMENT_DOSSIER = 1 } type_element;

/** En-tête d'un message. */
typedef struct {
    uint8_t type;      /**< type_message */
    uint8_t drapeaux;  /**< DRAPEAU_* */
    uint32_t longueur; /**< taille de la charge utile */
} entete_message;

/** Description d'un élément (listing ou transfert). */
typedef struct {
    type_element type;
    uint32_t mode;                    /**< droits Unix (st_mode & 0777) */
    uint64_t taille;                  /**< taille en octets (0 pour un dossier) */
    char chemin[LONGUEUR_CHEMIN_MAX]; /**< nom (listing) ou chemin relatif (transfert) */
} info_element;

/**
 * @brief Sérialise un en-tête de message en octets réseau (TAILLE_ENTETE octets).
 *
 * @param entete Structure d'en-tête source.
 * @param dst Tampon de destination d'au moins TAILLE_ENTETE octets.
 */
void protocole_encoder_entete(const entete_message *entete, uint8_t *dst);

/**
 * @brief Désérialise un en-tête de message depuis un tampon réseau.
 *
 * @param src Tampon source d'au moins TAILLE_ENTETE octets.
 * @param entete Structure d'en-tête de destination.
 */
void protocole_decoder_entete(const uint8_t *src, entete_message *entete);

/**
 * @brief Sérialise une structure info_element dans un tampon binaire.
 *
 * @param info Structure décrivant l'élément (fichier, dossier, etc.).
 * @param dst Tampon de destination.
 * @param cap Capacité disponible dans dst en octets.
 * @return Nombre d'octets écrits, ou -1 en cas d'erreur ou de capacité insuffisante.
 */
int protocole_encoder_info(const info_element *info, uint8_t *dst, size_t cap);

/**
 * @brief Désérialise un tampon binaire vers une structure info_element.
 *
 * @param src Tampon source contenant les données sérialisées.
 * @param len Taille disponible dans src en octets.
 * @param info Structure de destination à remplir.
 * @return Nombre d'octets lus, ou -1 en cas de données invalides ou tronquées.
 */
int protocole_decoder_info(const uint8_t *src, size_t len, info_element *info);

#endif

# LP25 : serveur et client FTP en C

## 1. Le sujet en bref

Un **serveur** (`serveur_ftp`) et un **client** (`client_ftp`) en C, qui communiquent en TCP pour :

| Action | Option client | Remarque |
|---|---|---|
| Envoi brut d'un fichier/dossier | `-u` | animation « Mario » |
| Envoi compressé (zip/zlib, blocs binaires) | `-z` | animation « Sonic » |
| Téléchargement d'un ou plusieurs éléments | `-d` | |
| Suppression sur le serveur | `-r` | selon les droits |
| Menu interactif ncurses | `-i` ou aucune action | navigation source + serveur |

Autres options client : `-h`, `-s` serveur, `-P` port (défaut 2121), `-p` mot de passe (sinon demandé), `-f` chemin source.
Options serveur : `-h`, `-P` port, `-p` mot de passe, `-r` racine servie, `-m` multi-connexions (sinon un client à la fois).


## 2. Vue d'ensemble

```mermaid
flowchart LR
    subgraph Client["client_ftp"]
        CM["client/main.c<br/>options getopt"] --> CC["client/client.c<br/>actions"]
        UI["client/interface.c<br/>menu ncurses"] --> CC
        AN["client/animation.c<br/>Mario / Sonic"]
    end
    subgraph Serveur["serveur_ftp"]
        SM["serveur/main.c<br/>options getopt"] --> SS["serveur/serveur.c<br/>accept + requêtes"]
        SS --> SA["serveur/authentification.c"]
        SS --> FS["serveur/fichiers.c<br/>list, delete, chemins"]
    end
    CC --> TR["transfert/<br/>blocs + compression"]
    SS --> TR
    TR -. rappel_progression .-> AN
    CC --> NET["reseau/<br/>sockets + messages"]
    SS --> NET
    TR --> NET
    NET --> PR["commun/protocole<br/>format des messages"]
```

## 3. Arborescence

```
lp25-ftp/
├── Makefile                  # make, make clean, make format
├── docs/                     # sujet, architecture
└── src/
    ├── commun/               # Poste 1
    │   ├── protocole.h       # types de messages, codes d'erreur, info_element
    │   └── protocole.c       # encodage / décodage en ordre réseau
    ├── reseau/               # Poste 1
    │   ├── reseau.h
    │   └── reseau.c          # sockets, envoyer_tout / recevoir_tout, envoi / réception de messages
    ├── transfert/            # Poste 2
    │   ├── transfert.h
    │   ├── transfert.c       # blocs, parcours récursif, statistiques de débit
    │   ├── compression.h
    │   └── compression.c     # zlib
    ├── serveur/              # Poste 3
    │   ├── serveur.h
    │   ├── main.c            # options du serveur
    │   ├── serveur.c         # boucle accept, mono puis multi, aiguillage des requêtes
    │   ├── authentification.c # vérification du mot de passe
    │   └── fichiers.c        # list, delete, confinement dans la racine
    └── client/               # Poste 4
        ├── client.h
        ├── main.c            # options du client, mode direct
        ├── client.c          # connexion, auth, upload, download, remove, list
        ├── interface.h
        ├── interface.c       # menu ncurses
        └── animation.c       # Mario / Sonic
```

Les includes s'écrivent avec le dossier : `#include "reseau/reseau.h"`. On voit ainsi tout de suite de quel module vient une fonction.


## 4. Interfaces des modules

| Module | Fonctions principales |
|---|---|
| `commun/protocole` | `protocole_encoder_entete`, `protocole_decoder_entete`, `protocole_encoder_element`, `protocole_decoder_element` |
| `reseau` | `reseau_ecouter`, `reseau_accepter`, `reseau_connecter`, `reseau_envoyer_tout`, `reseau_recevoir_tout`, `reseau_envoyer_message`, `reseau_recevoir_message`, `reseau_envoyer_erreur` |
| `transfert` | `transfert_taille_totale`, `transfert_envoyer_chemin`, `transfert_recevoir_chemin`, type `rappel_progression` et `stats_transfert` |
| `transfert/compression` | `compresser_bloc`, `decompresser_bloc` |
| `serveur` | `serveur_lancer`, `serveur_traiter_client`, `serveur_verifier_mot_de_passe`, `fichiers_resoudre_chemin`, `fichiers_lister`, `fichiers_supprimer_recursif` |
| `client` | `client_connecter`, `client_envoyer`, `client_telecharger`, `client_supprimer`, `client_lister`, `client_deconnecter` |
| `client/interface` | `interface_lancer`, `animation_progression` |



## 5. Répartition à 4

| Personne | Partie | Contenu |
|---|---|---|
| **Mathias** | Client : options, saisie, menu ncurses, animations | `client/main.c` (getopt_long, saisie du mot de passe sans écho et du chemin source), `client/client.c` (connexion, actions), `client/interface.c` (deux panneaux source/serveur, navigation, sélection multiple, actions), `client/animation.c` (Mario, Sonic) |
| **Louis**  | Serveur | `serveur/`, mono/multi avec `fork`, authentification, `fichiers.c` (lister, télécharger, recevoir, supprimer récursif, confinement dans la racine, droits) |
| **Arthur** | Transfert + compression | `transfert.c` (blocs, parcours récursif des dossiers, recréation côté réception, stats de débit), `compression.c` (zlib) |
| **Antoine** | Réseau + protocole | `commun/protocole.*` (encodage des messages), `reseau/` (sockets, envoi et réception de messages), `Makefile` |




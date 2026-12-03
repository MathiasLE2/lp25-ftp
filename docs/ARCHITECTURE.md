# LP25 : serveur et client FTP en C (proposition d'architecture)

Proposition de départ, rédigée à partir du README du dépôt `KodjoTossou/lp25-a26` (3 décembre 2026). Tout est à discuter en équipe, mais le point 4 (protocole) doit être figé **avant** que chacun code sa partie.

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

**Évaluation** : soutenance de 10 min à 4 (temps de parole équilibrés) + 10 min de questions, et le code : `make` qui compile, historique git avec des commits de **tous** les membres, gestion des erreurs, conventions de code, doxygen, peu de fuites (valgrind). **Doit compiler sous Linux, sinon −5/20.**

Le README ne donne **aucune date de rendu ni de soutenance** : à vérifier sur Moodle ou auprès de l'enseignant.

## 2. Vue d'ensemble

Un dossier par module du sujet, et chaque dossier a un seul responsable. La liste des tâches par personne est dans [TACHES.md](TACHES.md). Les noms sont en français : `network` du sujet devient `reseau/`, `server` devient `serveur/`, `transfer` devient `transfert/`, et `client` reste `client/`. La correspondance complète anglais, français est dans [NOMS.md](NOMS.md).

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

Règle de dépendance : une flèche va toujours vers le bas. `reseau` ne connaît ni les fichiers ni l'écran, `transfert` ne connaît pas l'écran (il appelle juste un `rappel_progression`), et ni `client` ni `serveur` ne s'appellent entre eux.

## 3. Arborescence

```
lp25-ftp/
├── Makefile                  # make, make clean, make format
├── docs/                     # sujet, architecture
└── src/
    ├── commun/               # réseau : à attribuer
    │   ├── protocole.h       # types de messages, codes d'erreur, info_element
    │   └── protocole.c       # encodage / décodage en ordre réseau
    ├── reseau/               # réseau : à attribuer
    │   ├── reseau.h
    │   └── reseau.c          # sockets, envoyer_tout / recevoir_tout, envoi / réception de messages
    ├── transfert/            # Arthur
    │   ├── transfert.h
    │   ├── transfert.c       # blocs, parcours récursif, statistiques de débit
    │   ├── compression.h
    │   └── compression.c     # zlib
    ├── serveur/              # serveur : à attribuer
    │   ├── serveur.h
    │   ├── main.c            # options du serveur
    │   ├── serveur.c         # boucle accept, mono puis multi, aiguillage des requêtes
    │   ├── authentification.c # vérification du mot de passe
    │   └── fichiers.c        # list, delete, confinement dans la racine
    └── client/               # Mathias
        ├── client.h
        ├── main.c            # options du client, mode direct
        ├── client.c          # connexion, auth, upload, download, remove, list
        ├── interface.h
        ├── interface.c       # menu ncurses
        └── animation.c       # Mario / Sonic
```

Les includes s'écrivent avec le dossier : `#include "reseau/reseau.h"`. On voit ainsi tout de suite de quel module vient une fonction.

**Nommage** : chaque fonction publique porte le préfixe de son module (`protocole_`, `reseau_`, `transfert_`, `compresser_`, `serveur_`, `fichiers_`, `client_`, `interface_`, `animation_`). Tout le reste est `static` dans son `.c`.

## 4. Protocole applicatif (le contrat entre les 4 parties)

Chaque message = un en-tête de 8 octets + une charge utile. Les structures de `protocole.h` ne sont **jamais envoyées telles quelles** (le compilateur peut y ajouter du remplissage) : `protocole.c` écrit chaque champ un par un, en ordre réseau.

| Octets | Champ | Rôle |
|---|---|---|
| 0 | `type` | un des 12 `type_message` |
| 1 | `flags` | `DRAPEAU_COMPRESSE`… |
| 2-3 | réservé | 0 |
| 4-7 | `length` | taille de la charge utile |

Les 12 types : `MSG_AUTH`, `MSG_OK`, `MSG_ERREUR`, `MSG_LISTER`, `MSG_FIN_LISTE`, `MSG_TELECHARGER`, `MSG_SUPPRIMER`, `MSG_ELEMENT`, `MSG_BLOC`, `MSG_FIN_ELEMENT`, `MSG_FIN_TRANSFERT`, `MSG_FIN_SESSION`.

### Envoi d'un fichier (`-u`, un seul client)

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Serveur
    C->>S: MSG_AUTH "secret"
    S-->>C: MSG_OK
    C->>S: MSG_ELEMENT (fichier, "rapport.txt", taille, droits)
    loop pour chaque bloc de 64 Kio
        C->>S: MSG_BLOC
    end
    C->>S: MSG_FIN_ELEMENT
    C->>S: MSG_FIN_TRANSFERT
    S-->>C: MSG_OK (ou MSG_ERREUR + code)
    C->>S: MSG_FIN_SESSION
```

- **Dossier** : on répète `ELEMENT / BLOC… / FIN_ELEMENT` pour chaque élément, avec des chemins relatifs ; un dossier n'a pas de blocs.
- **Téléchargement** : `MSG_TELECHARGER` puis le serveur renvoie la même séquence dans l'autre sens. Une seule fonction d'envoi et une seule de réception servent donc des deux côtés.
- **Listing** : `MSG_LISTER`, puis le serveur répond par N `MSG_ELEMENT` et un `MSG_FIN_LISTE`.
- **Suppression** : `MSG_SUPPRIMER`, réponse `MSG_OK` ou `MSG_ERREUR`.
- **Compression** : chaque bloc est compressé avec zlib, `DRAPEAU_COMPRESSE` est levé et la charge utile commence par la taille décompressée (4 octets).

## 5. Interfaces des modules

Les signatures complètes et commentées sont dans les `.h` de chaque dossier ; ce sont elles qui font foi. Résumé :

| Module | Fonctions principales |
|---|---|
| `commun/protocole` | `protocole_encoder_entete`, `protocole_decoder_entete`, `protocole_encoder_element`, `protocole_decoder_element` |
| `reseau` | `reseau_ecouter`, `reseau_accepter`, `reseau_connecter`, `reseau_envoyer_tout`, `reseau_recevoir_tout`, `reseau_envoyer_message`, `reseau_recevoir_message`, `reseau_envoyer_erreur` |
| `transfert` | `transfert_taille_totale`, `transfert_envoyer_chemin`, `transfert_recevoir_chemin`, type `rappel_progression` et `stats_transfert` |
| `transfert/compression` | `compresser_bloc`, `decompresser_bloc` |
| `serveur` | `serveur_lancer`, `serveur_traiter_client`, `serveur_verifier_mot_de_passe`, `fichiers_resoudre_chemin`, `fichiers_lister`, `fichiers_supprimer_recursif` |
| `client` | `client_connecter`, `client_envoyer`, `client_telecharger`, `client_supprimer`, `client_lister`, `client_deconnecter` |
| `client/interface` | `interface_lancer`, `animation_progression` |

L'animation est un `rappel_progression` : `transfert` l'appelle après chaque bloc avec le nombre d'octets faits, le total et le débit. Le nombre de colis dépend de la taille totale, la vitesse du personnage du débit mesuré. Mario porte les colis de A à B, Sonic fait des allers-retours.

## 6. Répartition à 4

Répartition au 3 décembre : Mathias et Arthur ont choisi leur partie. Louis et Antoine doivent encore se répartir les parties « réseau » et « serveur ».

| Personne | Partie | Contenu |
|---|---|---|
| **Mathias** | Client : options, saisie, menu ncurses, animations | `client/main.c` (getopt_long, saisie du mot de passe sans écho et du chemin source), `client/client.c` (connexion, actions), `client/interface.c` (deux panneaux source/serveur, navigation, sélection multiple, actions), `client/animation.c` (Mario, Sonic) |
| **À attribuer (Louis ou Antoine)** | Serveur | `serveur/`, mono/multi avec `fork`, authentification, `fichiers.c` (lister, télécharger, recevoir, supprimer récursif, confinement dans la racine, droits) |
| **Arthur** | Transfert + compression | `transfert.c` (blocs, parcours récursif des dossiers, recréation côté réception, stats de débit), `compression.c` (zlib) |
| **À attribuer (Louis ou Antoine)** | Réseau + protocole | `commun/protocole.*` (encodage des messages), `reseau/` (sockets, envoi et réception de messages), `Makefile` |

Chacun écrit aussi les commentaires doxygen et les tests de sa partie, et présente sa partie pendant ~2 min 30 à la soutenance.

## 7. Ordre de réalisation

Choix de l'équipe : on fait d'abord fonctionner **un seul client à la fois** (mode par défaut du sujet), puis on ajoute le mode `-m` plusieurs clients.

### Phase 1 : un seul client

1. **Les quatre ensemble (1 séance)** : valider ce document et figer `protocole.h`. Chacun crée sa branche.
2. **En parallèle, sans attendre les autres** :
   - Réseau (Louis ou Antoine) : `reseau/reseau.c` et `commun/protocole.c` en premier, car les autres en dépendent.
   - Serveur (Louis ou Antoine) : boucle du serveur mono-connexion (`listen`, puis `accept` d'un client, traitement, retour à `accept`), authentification, `fichiers_resoudre_chemin` et `fichiers_lister`.
   - Arthur : `compression.c` et `transfert_taille_totale`, testables seuls ; puis l'envoi d'un fichier en blocs, testé dans un fichier local.
   - Mathias : options du client (`client/main.c`), menu ncurses sur le disque local et animations Mario et Sonic avec un faux débit.
3. **Premier bout en bout** : authentification, LIST, envoi brut d'un fichier, téléchargement.
4. **Compléter** : dossiers récursifs, suppression, compression, branchement de l'UI et des animations sur le vrai débit.

### Phase 2 : plusieurs clients

5. **Mode `-m`** (serveur) : après `accept`, `fork()` ; le fils traite le client et se termine, le père retourne à `accept`. Ajouter un gestionnaire `SIGCHLD` avec `waitpid(-1, NULL, WNOHANG)` pour éviter les zombies. Comme `serveur_traiter_client` est déjà isolée en phase 1, c'est une vingtaine de lignes.
6. **Tests à plusieurs** : deux clients qui envoient en même temps, deux clients sur le même fichier.

### Fin de projet

7. **Robustesse** : cas d'erreur (pointeurs NULL, connexion coupée, chemin inexistant, droits refusés, `../`), `valgrind` sur client et serveur, relecture croisée des conventions.
8. **Soutenance** : contexte, choix techniques (protocole, fork vs threads, zlib), difficultés, RETEX, conclusion.

## 8. Points à faire confirmer par l'enseignant

- Date de rendu et de soutenance.
- zlib (`-lz`) est-il accepté comme algorithme « de type zip » ?
- Que veut dire « le contenu qui lui appartient » et « les droits » avec un seul mot de passe : simples droits Unix (`access()`) ou notion de propriétaire par utilisateur ?

## 9. Règles d'équipe conseillées

- Une branche par fonctionnalité, fusion par pull request relue par un autre membre.
- Chacun commite avec son propre compte (l'historique est noté).
- Compiler avec `-Wall -Wextra -Werror` dès le début, et tester sous Linux.

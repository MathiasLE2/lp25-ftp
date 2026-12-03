# LP25 : serveur et client FTP en C (proposition d'architecture)

Proposition de départ, rédigée à partir du README du dépôt `KodjoTossou/lp25-a26` (3 décembre 2026). Tout est à discuter en équipe, mais le point 4 (protocole) doit être figé **avant** que chacun code sa partie.

## 1. Le sujet en bref

Un **serveur** (`ftp_server`) et un **client** (`ftp_client`) en C, qui communiquent en TCP pour :

| Action | Option client | Remarque |
|---|---|---|
| Envoi brut d'un fichier/dossier | `-u` | animation « Mario » |
| Envoi compressé (zip/zlib, chunks binaires) | `-z` | animation « Sonic » |
| Téléchargement d'un ou plusieurs éléments | `-d` | |
| Suppression sur le serveur | `-r` | selon les droits |
| Menu interactif ncurses | `-i` ou aucune action | navigation source + serveur |

Autres options client : `-h`, `-s` serveur, `-P` port (défaut 2121), `-p` mot de passe (sinon demandé), `-f` chemin source.
Options serveur : `-h`, `-P` port, `-p` mot de passe, `-r` racine servie, `-m` multi-connexions (sinon un client à la fois).

**Évaluation** : soutenance de 10 min à 4 (temps de parole équilibrés) + 10 min de questions, et le code : `make` qui compile, historique git avec des commits de **tous** les membres, gestion des erreurs, conventions de code, doxygen, peu de fuites (valgrind). **Doit compiler sous Linux, sinon −5/20.**

Le README ne donne **aucune date de rendu ni de soutenance** : à vérifier sur Moodle ou auprès de l'enseignant.

## 2. Vue d'ensemble

Un dossier par module du sujet, et chaque dossier a un seul responsable.

```mermaid
flowchart LR
    subgraph Client["ftp_client"]
        CM["client/main.c<br/>options getopt"] --> CC["client/client.c<br/>actions"]
        UI["client/ui.c<br/>menu ncurses"] --> CC
        AN["client/animation.c<br/>Mario / Sonic"]
    end
    subgraph Serveur["ftp_server"]
        SM["server/main.c<br/>options getopt"] --> SS["server/server.c<br/>accept + requêtes"]
        SS --> SA["server/auth.c"]
        SS --> FS["server/fs_ops.c<br/>list, delete, chemins"]
    end
    CC --> TR["transfer/<br/>chunks + compression"]
    SS --> TR
    TR -. progress_cb .-> AN
    CC --> NET["network/<br/>sockets + messages"]
    SS --> NET
    TR --> NET
    NET --> PR["common/protocol<br/>format des messages"]
```

Règle de dépendance : une flèche va toujours vers le bas. `network` ne connaît ni les fichiers ni l'écran, `transfer` ne connaît pas l'écran (il appelle juste un `progress_cb`), et ni `client` ni `server` ne s'appellent entre eux.

## 3. Arborescence

```
lp25-ftp/
├── Makefile                  # make, make clean, make format
├── docs/                     # sujet, architecture
└── src/
    ├── common/               # Mathias
    │   ├── protocol.h        # types de messages, codes d'erreur, entry_info
    │   └── protocol.c        # encodage / décodage en ordre réseau
    ├── network/              # Mathias
    │   ├── network.h
    │   └── network.c         # sockets, send_all / recv_all, envoi / réception de messages
    ├── transfer/             # Antoine
    │   ├── transfer.h
    │   ├── transfer.c        # chunks, parcours récursif, statistiques de débit
    │   ├── compress.h
    │   └── compress.c        # zlib
    ├── server/               # Louis
    │   ├── server.h
    │   ├── main.c            # options du serveur
    │   ├── server.c          # boucle accept, mono puis multi, aiguillage des requêtes
    │   ├── auth.c            # vérification du mot de passe
    │   └── fs_ops.c          # list, delete, confinement dans la racine
    └── client/               # Mathias (main, client) et Arthur (ui, animation)
        ├── client.h
        ├── main.c            # options du client, mode direct
        ├── client.c          # connexion, auth, upload, download, remove, list
        ├── ui.h
        ├── ui.c              # menu ncurses
        └── animation.c       # Mario / Sonic
```

Les includes s'écrivent avec le dossier : `#include "network/network.h"`. On voit ainsi tout de suite de quel module vient une fonction.

**Nommage** : chaque fonction publique porte le préfixe de son module (`proto_`, `net_`, `transfer_`, `compress_`, `server_`, `fs_`, `client_`, `ui_`, `anim_`). Tout le reste est `static` dans son `.c`.

## 4. Protocole applicatif (le contrat entre les 4 parties)

Chaque message = un en-tête de 8 octets + une charge utile. Les structures de `protocol.h` ne sont **jamais envoyées telles quelles** (le compilateur peut y ajouter du remplissage) : `protocol.c` écrit chaque champ un par un, en ordre réseau.

| Octets | Champ | Rôle |
|---|---|---|
| 0 | `type` | un des 12 `msg_type` |
| 1 | `flags` | `FLAG_COMPRESSED`… |
| 2-3 | réservé | 0 |
| 4-7 | `length` | taille de la charge utile |

Les 12 types : `AUTH`, `OK`, `ERR`, `LIST`, `LIST_END`, `GET`, `DELETE`, `ENTRY`, `CHUNK`, `ENTRY_END`, `TRANSFER_END`, `BYE`.

### Envoi d'un fichier (`-u`, un seul client)

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Serveur
    C->>S: MSG_AUTH "secret"
    S-->>C: MSG_OK
    C->>S: MSG_ENTRY (fichier, "rapport.txt", taille, droits)
    loop pour chaque bloc de 64 Kio
        C->>S: MSG_CHUNK
    end
    C->>S: MSG_ENTRY_END
    C->>S: MSG_TRANSFER_END
    S-->>C: MSG_OK (ou MSG_ERR + code)
    C->>S: MSG_BYE
```

- **Dossier** : on répète `ENTRY / CHUNK… / ENTRY_END` pour chaque élément, avec des chemins relatifs ; un dossier n'a pas de chunks.
- **Téléchargement** : `MSG_GET` puis le serveur renvoie la même séquence dans l'autre sens. Une seule fonction d'envoi et une seule de réception servent donc des deux côtés.
- **Listing** : `MSG_LIST`, puis le serveur répond par N `MSG_ENTRY` et un `MSG_LIST_END`.
- **Suppression** : `MSG_DELETE`, réponse `MSG_OK` ou `MSG_ERR`.
- **Compression** : chaque chunk est compressé avec zlib, `FLAG_COMPRESSED` est levé et la charge utile commence par la taille décompressée (4 octets).

## 5. Interfaces des modules

Les signatures complètes et commentées sont dans les `.h` de chaque dossier ; ce sont elles qui font foi. Résumé :

| Module | Fonctions principales |
|---|---|
| `common/protocol` | `proto_encode_header`, `proto_decode_header`, `proto_encode_entry`, `proto_decode_entry` |
| `network` | `net_listen`, `net_accept`, `net_connect`, `net_send_all`, `net_recv_all`, `net_send_msg`, `net_recv_msg`, `net_send_error` |
| `transfer` | `transfer_total_size`, `transfer_send_path`, `transfer_recv_path`, type `progress_cb` et `transfer_stats` |
| `transfer/compress` | `compress_chunk`, `decompress_chunk` |
| `server` | `server_run`, `server_handle_client`, `server_check_password`, `fs_resolve_safe`, `fs_list`, `fs_delete_recursive` |
| `client` | `client_connect`, `client_upload`, `client_download`, `client_remove`, `client_list`, `client_disconnect` |
| `client/ui` | `ui_run`, `anim_progress` |

L'animation est un `progress_cb` : `transfer` l'appelle après chaque chunk avec le nombre d'octets faits, le total et le débit. Le nombre de colis dépend de la taille totale, la vitesse du personnage du débit mesuré. Mario porte les colis de A à B, Sonic fait des allers-retours.

## 6. Répartition à 4

Attribution proposée, à échanger librement selon les préférences de chacun (les quatre parts sont de taille comparable).

| Personne | Partie | Contenu |
|---|---|---|
| **Mathias** | Réseau + protocole + mode direct client | `common/protocol.*`, `network/`, `Makefile`, `client/main.c` (getopt_long, saisie du mot de passe sans écho), `client.c` |
| **Louis** | Serveur | `server/main.c`, mono/multi avec `fork`, authentification, `fs_ops.c` (list, get, put, delete récursif, confinement dans la racine, droits) |
| **Antoine** | Transfert + compression | `transfer.c` (chunks, parcours récursif des dossiers, recréation côté réception, stats de débit), `compress.c` (zlib) |
| **Arthur** | Interface ncurses + animations | `ui.c` (deux panneaux source/serveur, navigation, sélection multiple, actions), `animation.c` (Mario, Sonic) |

Chacun écrit aussi les commentaires doxygen et les tests de sa partie, et présente sa partie pendant ~2 min 30 à la soutenance.

## 7. Ordre de réalisation

Choix de l'équipe : on fait d'abord fonctionner **un seul client à la fois** (mode par défaut du sujet), puis on ajoute le mode `-m` plusieurs clients.

### Phase 1 : un seul client

1. **Les quatre ensemble (1 séance)** : valider ce document et figer `protocol.h`. Chacun crée sa branche.
2. **En parallèle, sans attendre les autres** :
   - Mathias : `network.c` en premier (les autres en dépendent), puis `client/main.c` et `client.c`.
   - Louis : boucle du serveur mono-connexion (`listen`, puis `accept` d'un client, traitement, retour à `accept`), authentification, `fs_resolve_safe` et `fs_list`.
   - Antoine : `compress.c` et `transfer_total_size`, testables seuls ; puis l'envoi d'un fichier en chunks, testé dans un fichier local.
   - Arthur : menu ncurses sur le disque local et animations Mario et Sonic avec un faux débit.
3. **Premier bout en bout** : authentification, LIST, envoi brut d'un fichier, téléchargement.
4. **Compléter** : dossiers récursifs, suppression, compression, branchement de l'UI et des animations sur le vrai débit.

### Phase 2 : plusieurs clients

5. **Mode `-m`** (Louis) : après `accept`, `fork()` ; le fils traite le client et se termine, le père retourne à `accept`. Ajouter un gestionnaire `SIGCHLD` avec `waitpid(-1, NULL, WNOHANG)` pour éviter les zombies. Comme `server_handle_client` est déjà isolée en phase 1, c'est une vingtaine de lignes.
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

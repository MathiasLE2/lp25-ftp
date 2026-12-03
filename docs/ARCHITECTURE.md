# LP25 : serveur et client FTP en C (proposition d'architecture)

Proposition de départ, rédigée à partir du README du dépôt `KodjoTossou/lp25-a26` (3 décembre 2026). Tout est à discuter en équipe, mais le point 3 (protocole) doit être figé **avant** que chacun code sa partie.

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

## 2. Arborescence proposée

```
lp25-a26/
├── Makefile                 # make, make clean, cibles ftp_server et ftp_client
├── include/
│   ├── protocol.h           # types de messages, en-tête, codes d'erreur (COMMUN)
│   ├── network.h
│   ├── transfer.h
│   ├── server.h
│   └── client.h / ui.h
├── src/
│   ├── common/
│   │   ├── network.c        # sockets, send_all/recv_all, envoi/réception de messages
│   │   ├── transfer.c       # chunks, parcours de dossiers, progression
│   │   ├── compress.c       # zlib deflate/inflate par chunk
│   │   └── utils.c          # chemins, logs, erreurs
│   ├── server/
│   │   ├── main.c           # getopt_long serveur
│   │   ├── server.c         # accept, mono/multi (fork), boucle de requêtes
│   │   ├── auth.c
│   │   └── fs_ops.c         # list, get, put, delete, confinement dans la racine
│   └── client/
│       ├── main.c           # getopt_long client, mode direct
│       ├── client.c         # connexion, auth, appels haut niveau
│       ├── ui.c             # menu ncurses, deux panneaux, sélection
│       └── animation.c      # Mario / Sonic
└── docs/                    # Doxyfile, notes
```

Les fichiers de `src/common/` sont compilés dans les deux exécutables.

## 3. Protocole applicatif (le contrat entre les 4 parties)

Chaque message = un en-tête fixe + une charge utile, tous les entiers en **ordre réseau** (`htonl`/`ntohl`).

```c
/** En-tête commun à tous les messages (8 octets sur le fil). */
typedef struct {
    uint8_t type;       /**< msg_type */
    uint8_t flags;      /**< FLAG_COMPRESSED, FLAG_LAST... */
    uint16_t reserved;
    uint32_t length;    /**< taille de la charge utile en octets */
} msg_header;

typedef enum {
    MSG_AUTH = 1,      /* client -> serveur : mot de passe */
    MSG_OK,            /* réponse générique positive */
    MSG_ERR,           /* réponse négative : code d'erreur + texte */
    MSG_LIST,          /* demande le contenu d'un dossier (chemin relatif) */
    MSG_LIST_ENTRY,    /* une entrée : type, taille, droits, nom */
    MSG_LIST_END,
    MSG_PUT,           /* début d'envoi d'un élément : chemin, type, taille, mode */
    MSG_GET,           /* demande de téléchargement d'un élément */
    MSG_ENTRY,         /* annonce d'un fichier ou dossier dans un transfert */
    MSG_CHUNK,         /* bloc de données (compressé si FLAG_COMPRESSED) */
    MSG_ENTRY_END,     /* fin d'un fichier */
    MSG_TRANSFER_END,  /* fin du transfert complet */
    MSG_DELETE,        /* suppression d'un élément */
    MSG_BYE
} msg_type;
```

Déroulé type :
1. Connexion TCP, puis `MSG_AUTH` → `MSG_OK` ou `MSG_ERR` (et fermeture).
2. **Envoi** (`-u`/`-z`) : `MSG_PUT` puis, pour chaque élément de l'arborescence, `MSG_ENTRY` (dossier ou fichier, chemin relatif) suivi de N `MSG_CHUNK` et `MSG_ENTRY_END`, puis `MSG_TRANSFER_END`. Le serveur répond `MSG_OK` / `MSG_ERR`.
3. **Téléchargement** : `MSG_GET` → le serveur renvoie la même séquence `ENTRY / CHUNK / ENTRY_END / TRANSFER_END`. Une seule fonction d'envoi et une seule de réception servent donc dans les deux sens.
4. **Compression** : chaque chunk est compressé avec zlib (`compress2`/`uncompress`), `FLAG_COMPRESSED` levé, et la charge utile commence par la taille décompressée (`uint32_t`).

Taille de chunk conseillée : 64 Kio.

## 4. Interfaces des modules

### network (commun)
```c
int net_listen(uint16_t port, int backlog);
int net_accept(int listen_fd);
int net_connect(const char *host, uint16_t port);       /* getaddrinfo : IP ou DNS */
int net_send_all(int fd, const void *buf, size_t len);  /* gère les écritures partielles */
int net_recv_all(int fd, void *buf, size_t len);
int net_send_msg(int fd, uint8_t type, uint8_t flags, const void *payload, uint32_t len);
int net_recv_msg(int fd, msg_header *hdr, void **payload); /* payload alloué, à libérer */
```

### transfer (commun)
```c
typedef struct {
    uint64_t bytes_done;
    uint64_t bytes_total;
    double elapsed_s;
    double rate_bps;      /* débit mesuré, utilisé par l'animation */
} transfer_stats;

typedef void (*progress_cb)(const transfer_stats *stats, void *user_data);

int transfer_send_path(int fd, const char *path, bool compress, progress_cb cb, void *user_data);
int transfer_recv_path(int fd, const char *dest_dir, progress_cb cb, void *user_data);
uint64_t transfer_total_size(const char *path);  /* taille totale récursive, pour la barre */
```

### server
```c
typedef struct {
    uint16_t port;
    char *password;
    char *root;      /* résolu avec realpath() */
    bool multi;
} server_config;

int server_run(const server_config *cfg);
int fs_resolve_safe(const char *root, const char *rel, char *out, size_t out_size); /* refuse ../ */
int fs_list(int fd, const char *abs_path);
int fs_delete_recursive(const char *abs_path);
```
Mode multi : un `fork()` par client (pas d'état partagé, plus simple que les threads), avec `SIGCHLD` pour récupérer les fils. Mode mono : on traite le client avant d'appeler `accept` à nouveau.

### client
```c
typedef enum { MODE_INTERACTIVE, MODE_UPLOAD, MODE_COMPRESS, MODE_DOWNLOAD, MODE_REMOVE } client_mode;

typedef struct {
    char *host;
    uint16_t port;
    char *password;
    char *source;
    client_mode mode;
    char **targets;      /* éléments distants pour -d / -r */
    int target_count;
} client_config;

int client_connect(const client_config *cfg);   /* connexion + auth, retourne le fd */
int client_upload(int fd, const char *path, bool compress, progress_cb cb, void *ud);
int client_download(int fd, const char *remote, const char *local_dir, progress_cb cb, void *ud);
int client_remove(int fd, const char *remote);
int client_list(int fd, const char *remote, remote_entry **entries, size_t *count);
int ui_run(int fd, const client_config *cfg);   /* menu ncurses */
```

### animation
```c
void anim_progress(const transfer_stats *stats, void *user_data); /* branché comme progress_cb */
```
Le nombre de colis = taille totale / taille d'un colis (ex. un colis par chunk, plafonné à ce qui tient à l'écran), et la vitesse du personnage = débit mesuré ramené à la largeur de l'écran. Mario porte les colis de A à B, Sonic fait des allers-retours.

## 5. Répartition à 4

Attribution proposée, à échanger librement selon les préférences de chacun (les quatre parts sont de taille comparable).

| Personne | Partie | Contenu |
|---|---|---|
| **Mathias** | Réseau + protocole + mode direct client | `protocol.h`, `network.c`, `Makefile`, `client/main.c` (getopt_long, saisie du mot de passe sans écho), `client.c` |
| **Louis** | Serveur | `server/main.c`, mono/multi avec `fork`, authentification, `fs_ops.c` (list, get, put, delete récursif, confinement dans la racine, droits) |
| **Antoine** | Transfert + compression | `transfer.c` (chunks, parcours récursif des dossiers, recréation côté réception, stats de débit), `compress.c` (zlib) |
| **Arthur** | Interface ncurses + animations | `ui.c` (deux panneaux source/serveur, navigation, sélection multiple, actions), `animation.c` (Mario, Sonic) |

Chacun écrit aussi les commentaires doxygen et les tests de sa partie, et présente sa partie pendant ~2 min 30 à la soutenance.

## 6. Ordre de réalisation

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

## 7. Points à faire confirmer par l'enseignant

- Date de rendu et de soutenance.
- zlib (`-lz`) est-il accepté comme algorithme « de type zip » ?
- Que veut dire « le contenu qui lui appartient » et « les droits » avec un seul mot de passe : simples droits Unix (`access()`) ou notion de propriétaire par utilisateur ?

## 8. Règles d'équipe conseillées

- Une branche par fonctionnalité, fusion par pull request relue par un autre membre.
- Chacun commite avec son propre compte (l'historique est noté).
- Compiler avec `-Wall -Wextra -Werror` dès le début, et tester sous Linux.

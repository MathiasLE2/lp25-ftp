# LP25 - Serveur FTP et client en C

Projet de LP25 : un serveur et un client qui échangent des fichiers et des dossiers en TCP, sous Linux. Le protocole n'est pas le vrai FTP (RFC 959), c'est un protocole plus simple que nous avons défini nous-mêmes. Le client a un menu en ncurses et affiche une animation pendant les transferts.

## Compiler

Il faut gcc, make, zlib et ncurses. Sous Debian ou Ubuntu :

    sudo apt install build-essential zlib1g-dev libncurses-dev

Puis, à la racine du dépôt :

    make

On obtient deux programmes à la racine : `serveur_ftp` et `client_ftp`. `make clean` supprime tout ce qui a été généré.

## Lancer le serveur

    ./serveur_ftp -p MOT_DE_PASSE -r DOSSIER_RACINE [-P PORT] [-m]

- `-p` : mot de passe demandé aux clients
- `-r` : dossier que le serveur partage (les clients ne peuvent pas en sortir)
- `-P` : port d'écoute, 2121 par défaut
- `-m` : autoriser plusieurs clients en même temps (voir "Limites")
- `-h` : aide

## Lancer le client

    ./client_ftp -s SERVEUR [-P PORT] [-p MOT_DE_PASSE] [-f SOURCE] [-u | -z | -d | -r | -i] [ELEMENTS...]

- `-s` : adresse IP ou nom du serveur
- `-P` : port (2121 par défaut)
- `-p` : mot de passe. S'il manque, le client le demande sans l'afficher.
- `-f` : fichier ou dossier à envoyer. Avec `-d`, c'est le dossier local où on enregistre.
- `-u` : envoi brut
- `-z` : envoi compressé
- `-d` : téléchargement des éléments donnés à la fin de la commande
- `-r` : suppression des éléments donnés à la fin de la commande
- `-i` : menu interactif. C'est aussi ce qui se lance si on ne met aucune action.
- `-h` : aide

On ne peut mettre qu'une seule action à la fois.

Quelques exemples (serveur lancé en local sur /tmp/partage avec le mot de passe lp25) :

    ./client_ftp -s 127.0.0.1 -p lp25 -u -f mon_dossier
    ./client_ftp -s 127.0.0.1 -p lp25 -z -f rapport.pdf
    ./client_ftp -s 127.0.0.1 -p lp25 -d -f . mon_dossier/notes.txt
    ./client_ftp -s 127.0.0.1 -p lp25 -r mon_dossier/vieux.log
    ./client_ftp -s 127.0.0.1

## Le menu interactif

L'écran est coupé en deux : les fichiers locaux à gauche, ceux du serveur à droite.

- flèches haut/bas : déplacer le curseur
- Tab : passer d'un panneau à l'autre
- Entrée : entrer dans un dossier
- Retour arrière : remonter d'un dossier
- Espace : sélectionner ou désélectionner
- u : envoyer, z : envoyer en compressé, d : télécharger, r : supprimer
- q : quitter

S'il n'y a pas de sélection, l'action s'applique à l'élément sous le curseur.

## Organisation du code

    src/commun/     protocole : format des messages
    src/reseau/     sockets TCP, envoi et réception de messages
    src/transfert/  envoi par blocs, dossiers, compression zlib
    src/serveur/    options, mot de passe, listing, suppression, requêtes
    src/client/     options, actions, menu ncurses, animation
    docs/           architecture et répartition des tâches

Seul le module `reseau` touche directement aux sockets. Les autres passent par ses fonctions.

## Le protocole

Tout passe par une seule connexion TCP (le vrai FTP en utilise deux, nous avons gardé plus simple). Chaque message a un en-tête de 8 octets (type, drapeaux, taille des données) suivi des données. Les nombres sont écrits en ordre réseau, on n'envoie jamais une structure C telle quelle.

Les types de messages sont définis dans `src/commun/protocole.h` : `MSG_AUTH`, `MSG_OK`, `MSG_ERREUR`, `MSG_LISTER`, `MSG_FIN_LISTE`, `MSG_TELECHARGER`, `MSG_SUPPRIMER`, `MSG_ELEMENT`, `MSG_BLOC`, `MSG_FIN_ELEMENT`, `MSG_FIN_TRANSFERT` et `MSG_FIN_SESSION`.

Une session se passe comme ça : le client envoie `MSG_AUTH` avec le mot de passe, le serveur répond `MSG_OK` ou `MSG_ERREUR`. Ensuite le client peut lister, télécharger, supprimer ou envoyer.

Pour envoyer un fichier ou un dossier, on envoie un `MSG_ELEMENT` par élément (type, droits, taille, chemin relatif). Pour un fichier, il est suivi de ses `MSG_BLOC` puis d'un `MSG_FIN_ELEMENT`. Tout se termine par `MSG_FIN_TRANSFERT`. Le téléchargement utilise la même séquence dans l'autre sens, après un `MSG_TELECHARGER`.

Les blocs font 64 Ko au maximum. En mode compressé, chaque bloc est compressé séparément avec zlib. Un bloc compressé a le drapeau `DRAPEAU_COMPRESSE` et ses 4 premiers octets donnent la taille d'origine, ce qui permet de le décompresser. Si la compression ne fait pas gagner de place (fichier déjà compressé comme un jpg ou un zip), le bloc part tel quel, sans le drapeau.

## Nos choix

- Compresser bloc par bloc évite les fichiers temporaires et permet de mesurer l'avancement pendant le transfert.
- Un dossier n'est pas mis dans une archive : on envoie ses éléments un par un avec leur chemin relatif, et le récepteur recrée l'arborescence.
- Le serveur passe chaque chemin reçu par `realpath` et refuse tout ce qui sort de la racine. Le récepteur refuse aussi les chemins absolus et ceux qui contiennent `..`.
- Les liens symboliques sont ignorés, à l'envoi comme dans le listing.
- Le serveur ignore `SIGPIPE` pour ne pas s'arrêter quand un client part en plein envoi.

## Les animations

Le client dessine une scène avec une pile de colis à gauche (A, la source) et une à droite (B, la destination). Le sujet parle de Mario et de Sonic, nous avons dessiné nos propres personnages : un renard livreur qui porte les colis pour l'envoi brut, et un robot qui fait des allers-retours rapides pour l'envoi compressé.

Le nombre de colis dépend du temps de transport estimé (octets à envoyer divisés par le débit mesuré) et la position du personnage suit les octets réellement transférés. Si la sortie n'est pas un terminal, ou s'il est trop petit, on affiche une barre de progression en texte à la place.

## Tester

Un test simple en local :

    mkdir -p /tmp/partage
    ./serveur_ftp -p lp25 -r /tmp/partage &
    ./client_ftp -s 127.0.0.1 -p lp25 -u -f gros_fichier.bin
    cmp gros_fichier.bin /tmp/partage/gros_fichier.bin && echo identique

Les cas qu'on a surtout regardés : fichier vide, gros fichier, dossiers imbriqués, mauvais mot de passe, chemin avec `../`, envoi compressé d'un fichier déjà compressé.

Pour les fuites mémoire :

    valgrind --leak-check=full ./client_ftp -s 127.0.0.1 -p lp25 -u -f a.txt

ncurses laisse parfois des blocs "still reachable" à la fin, ce n'est pas une fuite de notre code.

## Limites

- L'option `-m` est acceptée mais le serveur ne traite pour l'instant qu'un client à la fois (il l'affiche au démarrage).
- Un envoi arrive toujours à la racine du serveur, même si on a navigué dans un sous-dossier dans le menu.
- Un seul essai de mot de passe, et le mot de passe circule en clair sur le réseau.
- Un fichier qui existe déjà sur le serveur est écrasé sans demander.
- Chaque panneau du menu affiche 256 éléments au maximum.

## Qui a fait quoi

- Mathias : client (options, menu, animation)
- Arthur : transfert et compression
- Antoine : réseau et protocole
- Louis : serveur

# Qui fait quoi

Chaque `TODO` du code indique son responsable entre crochets, par exemple `TODO [Arthur]`.
Pour voir ses tâches : `grep -rn "TODO \[Mathias\]" src`. Le réseau est le **Poste 1** et le serveur le **Poste 2**, en attendant que Louis et Antoine choisissent.
Cochez les cases au fur et à mesure (`- [x]`).

## Mathias : le client (`src/client/`)

- [ ] `main.c` : valider le port avec `strtol`
- [ ] `main.c` : demander le mot de passe sans écho (termios) et le chemin source s'ils manquent
- [ ] `client.c` : `client_connecter` (connexion puis `MSG_AUTH`)
- [ ] `client.c` : `client_lister`, `client_envoyer`, `client_telecharger`, `client_supprimer`
- [ ] `interface.c` : menu ncurses à deux panneaux (local / serveur), navigation, sélection multiple, actions
- [ ] `animation.c` : Mario (envoi brut) et Sonic (envoi compressé), vitesse et nombre de colis selon le débit

## Arthur : transfert et compression (`src/transfert/`)

- [ ] `compression.c` : `compresser_bloc` et `decompresser_bloc` (zlib)
- [ ] `transfert.c` : `transfert_taille_totale` (taille récursive)
- [ ] `transfert.c` : `transfert_envoyer_chemin` (un fichier, puis les dossiers récursifs, option compression)
- [ ] `transfert.c` : `transfert_recevoir_chemin` (recréer fichiers et dossiers, appeler le `rappel_progression`)

## Poste 1 : réseau et protocole (`src/reseau/`, `src/commun/`), Louis ou Antoine

À faire **en premier**, les autres parties en dépendent.

- [ ] `protocole.c` : encoder et décoder l'en-tête et `info_element` en ordre réseau
- [ ] `reseau.c` : `reseau_envoyer_tout` et `reseau_recevoir_tout`
- [ ] `reseau.c` : `reseau_envoyer_message`, `reseau_recevoir_message`, `reseau_envoyer_erreur`
- [ ] `reseau.c` : `reseau_ecouter`, `reseau_accepter`, `reseau_connecter` (IP ou nom DNS)
- [ ] `Makefile` : le garder à jour

## Poste 2 : serveur (`src/serveur/`), Louis ou Antoine

- [ ] `main.c` : valider le port, résoudre la racine avec `realpath()`
- [ ] `authentification.c` : `serveur_verifier_mot_de_passe`
- [ ] `fichiers.c` : `fichiers_resoudre_chemin` (refuser toute sortie de la racine)
- [ ] `fichiers.c` : `fichiers_lister`, `fichiers_supprimer_recursif`
- [ ] `serveur.c` : `serveur_lancer` en mode un seul client, puis `serveur_traiter_client`
- [ ] `serveur.c` : phase 2, mode `-m` avec `fork()` et `SIGCHLD`

## Tout le monde

- [ ] Commentaires doxygen sur ses fonctions
- [ ] Passer `valgrind` sur sa partie
- [ ] Préparer ~2 min 30 de soutenance sur sa partie

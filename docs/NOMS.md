# Correspondance des noms (anglais, français)

Les noms du code sont en français, sans accents. Les options de la ligne de commande (`--server`, `--password`…) restent celles imposées par le sujet.

## Dossiers et fichiers

| Avant | Maintenant |
|---|---|
| `src/common/` | `src/commun/` |
| `src/network/` | `src/reseau/` |
| `src/transfer/` | `src/transfert/` |
| `src/server/` | `src/serveur/` |
| `protocol.h / .c` | `protocole.h / .c` |
| `network.h / .c` | `reseau.h / .c` |
| `transfer.h / .c` | `transfert.h / .c` |
| `compress.h / .c` | `compression.h / .c` |
| `server.h / .c` | `serveur.h / .c` |
| `auth.c` | `authentification.c` |
| `fs_ops.c` | `fichiers.c` |
| `ui.h / .c` | `interface.h / .c` |
| `ftp_server, ftp_client` | `serveur_ftp, client_ftp` |

## Types

| Avant | Maintenant |
|---|---|
| `msg_header` | `entete_message` |
| `msg_type` | `type_message` |
| `err_code` | `code_erreur` |
| `entry_type` | `type_element` |
| `entry_info` | `info_element` |
| `transfer_stats` | `stats_transfert` |
| `progress_cb` | `rappel_progression` |
| `server_config` | `config_serveur` |
| `client_config` | `config_client` |
| `client_mode` | `mode_client` |
| `remote_entry` | `element_distant` |

## Messages du protocole

| Avant | Maintenant |
|---|---|
| `MSG_ERR` | `MSG_ERREUR` |
| `MSG_LIST` | `MSG_LISTER` |
| `MSG_LIST_END` | `MSG_FIN_LISTE` |
| `MSG_GET` | `MSG_TELECHARGER` |
| `MSG_DELETE` | `MSG_SUPPRIMER` |
| `MSG_ENTRY` | `MSG_ELEMENT` |
| `MSG_CHUNK` | `MSG_BLOC` |
| `MSG_ENTRY_END` | `MSG_FIN_ELEMENT` |
| `MSG_TRANSFER_END` | `MSG_FIN_TRANSFERT` |
| `MSG_BYE` | `MSG_FIN_SESSION` |

## Codes d'erreur

| Avant | Maintenant |
|---|---|
| `ERR_NONE` | `ERR_AUCUNE` |
| `ERR_NOT_FOUND` | `ERR_INTROUVABLE` |
| `ERR_BAD_PATH` | `ERR_CHEMIN_INVALIDE` |
| `ERR_IO` | `ERR_ENTREE_SORTIE` |
| `ERR_PROTOCOL` | `ERR_PROTOCOLE` |
| `ERR_BUSY` | `ERR_OCCUPE` |

## Constantes et énumérations

| Avant | Maintenant |
|---|---|
| `DEFAULT_PORT` | `PORT_PAR_DEFAUT` |
| `CHUNK_SIZE` | `TAILLE_BLOC` |
| `MAX_PATH_LEN` | `LONGUEUR_CHEMIN_MAX` |
| `HEADER_SIZE` | `TAILLE_ENTETE` |
| `ENTRY_FIXED_SIZE` | `TAILLE_FIXE_ELEMENT` |
| `MAX_PAYLOAD` | `TAILLE_DONNEES_MAX` |
| `FLAG_COMPRESSED` | `DRAPEAU_COMPRESSE` |
| `ENTRY_FILE` | `ELEMENT_FICHIER` |
| `ENTRY_DIR` | `ELEMENT_DOSSIER` |
| `MODE_INTERACTIVE` | `MODE_INTERACTIF` |
| `MODE_UPLOAD` | `MODE_ENVOI` |
| `MODE_COMPRESS` | `MODE_ENVOI_COMPRESSE` |
| `MODE_DOWNLOAD` | `MODE_TELECHARGEMENT` |
| `MODE_REMOVE` | `MODE_SUPPRESSION` |

## Fonctions

| Avant | Maintenant |
|---|---|
| `proto_encode_header` | `protocole_encoder_entete` |
| `proto_decode_header` | `protocole_decoder_entete` |
| `proto_encode_entry` | `protocole_encoder_element` |
| `proto_decode_entry` | `protocole_decoder_element` |
| `net_listen` | `reseau_ecouter` |
| `net_accept` | `reseau_accepter` |
| `net_connect` | `reseau_connecter` |
| `net_send_all` | `reseau_envoyer_tout` |
| `net_recv_all` | `reseau_recevoir_tout` |
| `net_send_msg` | `reseau_envoyer_message` |
| `net_recv_msg` | `reseau_recevoir_message` |
| `net_send_error` | `reseau_envoyer_erreur` |
| `transfer_total_size` | `transfert_taille_totale` |
| `transfer_send_path` | `transfert_envoyer_chemin` |
| `transfer_recv_path` | `transfert_recevoir_chemin` |
| `compress_chunk` | `compresser_bloc` |
| `decompress_chunk` | `decompresser_bloc` |
| `server_run` | `serveur_lancer` |
| `server_handle_client` | `serveur_traiter_client` |
| `server_check_password` | `serveur_verifier_mot_de_passe` |
| `fs_resolve_safe` | `fichiers_resoudre_chemin` |
| `fs_list` | `fichiers_lister` |
| `fs_delete_recursive` | `fichiers_supprimer_recursif` |
| `client_connect` | `client_connecter` |
| `client_upload` | `client_envoyer` |
| `client_download` | `client_telecharger` |
| `client_remove` | `client_supprimer` |
| `client_list` | `client_lister` |
| `client_free_list` | `client_liberer_liste` |
| `client_disconnect` | `client_deconnecter` |
| `ui_run` | `interface_lancer` |
| `anim_progress` | `animation_progression` |
| `print_usage` | `afficher_aide` |

## Champs et paramètres

| Avant | Maintenant |
|---|---|
| `bytes_done` | `octets_faits` |
| `bytes_total` | `octets_total` |
| `elapsed_s` | `duree_s` |
| `rate_bps` | `debit_octets_s` |
| `target_count` | `nb_cibles` |
| `user_data` | `donnees_utilisateur` |
| `dest_dir` | `dossier_dest` |
| `local_dir` | `dossier_local` |
| `abs_path` | `chemin_absolu` |
| `out_size` | `taille_sortie` |
| `buf_size` | `taille_tampon` |
| `is_dir` | `est_dossier` |
| `long_opts` | `options_longues` |
| `path_len` | `longueur_chemin` |
| `src_len` | `longueur_src` |
| `dst_len` | `longueur_dst` |
| `raw_len` | `longueur_brute` |
| `listen_fd` | `fd_ecoute` |
| `length`, `size`, `path`, `name` | `longueur`, `taille`, `chemin`, `nom` |
| `password`, `root`, `host`, `targets` | `mot_de_passe`, `racine`, `hote`, `cibles` |
| `payload`, `buf`, `flags`, `cb` | `donnees`, `tampon`, `drapeaux`, `rappel` |

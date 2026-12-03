# LP25 : serveur et client FTP

Projet LP25 (A26) à 4 personnes. Sujet : [docs/SUJET.md](docs/SUJET.md). Architecture et répartition : [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Compiler (Linux)

Dépendances : `gcc`, `make`, `libncurses-dev`, `zlib1g-dev`.

```sh
make            # produit ftp_server et ftp_client
make clean
```

## Lancer

```sh
./ftp_server -p secret -r ./partage [-P 2121] [-m]
./ftp_client -s 127.0.0.1 -p secret -f fichier.txt -u
./ftp_client -s 127.0.0.1 -p secret        # menu interactif
```

## Organisation

- Une branche par fonctionnalité, fusion par pull request relue par un autre membre.
- Chacun commite avec son propre compte.
- `make format` applique les conventions du sujet (clang-format), **sauf une** : le sujet veut les opérateurs collés dans l'en-tête des boucles `for` (`for (int i=0; i<n; ++i)`), ce que clang-format ne sait pas faire. Vérifiez les `for` à la main après un `make format`.

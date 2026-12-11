# C - File I/O

Ce dossier contient mes exercices d'entraînement sur les entrées/sorties fichiers en langage C (descripteurs de fichiers et appels système `open`, `close`, `read`, `write`).

## Contenu

- `main.h` : fichier d'en-tête contenant les prototypes des fonctions du projet.
- `0-read_textfile.c` : fonction `read_textfile` qui lit un fichier texte et affiche un nombre donné de caractères sur la sortie standard.

## Compilation

Les fichiers sont compilés sur Ubuntu 20.04 LTS avec `gcc` :

```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 <fichier_main.c> <fichier_fonction.c> -o <programme>

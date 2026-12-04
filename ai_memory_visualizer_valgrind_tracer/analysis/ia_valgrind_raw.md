# Analyse Valgrind : aliasing_example et heap_example

## 1. Contexte

- Environnement : Ubuntu sous WSL, Valgrind 3.26.0.
- Programmes analysés : `aliasing_example` et `heap_example` (compilés avec `-g`, pour que Valgrind donne les numéros de ligne).
- Commandes utilisées :

```
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=valgrind_aliasing.txt ./aliasing_example
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=valgrind_heap.txt ./heap_example
```

- Les rapports complets sont gardés dans `analysis/valgrind_aliasing.txt` et `analysis/valgrind_heap.txt`.

### Mots à connaître

- **Invalid read / invalid write** : le programme lit ou écrit dans une zone de mémoire qu'il n'a pas le droit d'utiliser.
- **Use-after-free** : utiliser un bloc du heap après l'avoir libéré avec `free`.
- **Definitely lost** : un bloc obtenu avec `malloc` n'est jamais libéré, et plus aucun pointeur ne permet de le retrouver. C'est une fuite de mémoire.

## 2. Comment j'ai travaillé et quelles IA j'ai utilisées

- **Claude** : pour m'aider à comprendre comment lire un rapport Valgrind et à organiser ce fichier.
- **Gemini** : pour interpréter les rapports Valgrind.
  - Prompt envoyé : Voici deux rapports Valgrind (aliasing_example et heap_example). Pour chaque problème signalé, donne : le type d'erreur, l'objet mémoire concerné (taille, ligne d'allocation) et la violation de durée de vie qui l'explique. Utilise la terminologie précise (use-after-free, fuite, etc.).
  - Sa réponse brute est gardée sans modification dans :`analysis/ia_valgrind_raw.md`]

Mes étapes :
1. Lancer Valgrind sur les deux programmes et lire les rapports.
2. Relier chaque message à une ligne du code et à ma carte mémoire de la tâche 0.
3. Demander une explication à une IA.
4. Comparer sa réponse avec le code et les rapports.

Pour moi, la réponse d'une IA est un point de départ à vérifier, pas une vérité.

## 3. `aliasing_example` : 3 erreurs

### 3.1 Rappel du programme

`make_numbers(5)` fait un `malloc` de 20 octets (5 entiers) et met 0, 11, 22, 33, 44 dedans. Dans `main`, `a` reçoit l'adresse du bloc, puis `b = a;` copie la même adresse : `a` et `b` sont des alias. `free(a)` (ligne 38) libère le bloc, mais `b` garde l'ancienne adresse.

### 3.2 Les erreurs signalées

| Ligne | Type d'erreur | Adresse touchée | Ce que fait le code |
|---|---|---|---|
| 42 | Invalid read of size 4 | 8 octets dans le bloc | lit `b[2]` |
| 44 | Invalid write of size 4 | 12 octets dans le bloc | écrit `b[3] = 1234` |
| 45 | Invalid read of size 4 | 12 octets dans le bloc | relit `b[3]` |

Pour les trois erreurs, Valgrind donne la même histoire du bloc :
- il a été créé par `malloc` dans `make_numbers` (ligne 12), appelée par `main` à la ligne 30 ;
- il a été libéré par `free` dans `main`, à la ligne 38 ;
- c'est un bloc de **20 octets**.

### 3.3 Mon explication

- **Type d'erreur** : use-after-free. Le bloc a été libéré à la ligne 38 par `free(a)`, mais `b` pointe toujours dessus (pointeur dangling).
- **Objet mémoire concerné** : le bloc de 20 octets du heap, créé par `make_numbers`.
- **Violation de durée de vie** : le bloc n'existe plus pour nous après le `free`. Les lignes 42, 44 et 45 l'utilisent quand même, par l'intermédiaire de `b`.
- **Quelle case est touchée** : un `int` fait 4 octets. 8 ÷ 4 = 2, donc la ligne 42 touche `b[2]`. 12 ÷ 4 = 3, donc les lignes 44 et 45 touchent `b[3]`.
- **Pourquoi `a` et `b` sont concernés** : ce sont des alias du même bloc. Un seul `free(a)` suffit à libérer le bloc pour les deux pointeurs.

### 3.4 Ce que Valgrind ne signale pas

- **La ligne 40** (`printf` de `b` avec `%p`) n'est pas signalée : elle affiche seulement la valeur de l'adresse, elle ne lit pas le contenu du bloc. Valgrind ne signale que les accès réels à la mémoire.
- **Aucune fuite** : Valgrind dit « All heap blocks were freed -- no leaks are possible ». Le bloc a bien été libéré, mais il est ensuite mal utilisé.

### 3.5 Une observation intéressante

Sous Valgrind, `b[2]` affichait encore `22` après le `free`. Dans mon exécution normale (sans Valgrind), il affichait `-1435067709`. Dans la trace de Valgrind, on voit `vg_replace_malloc.c` : Valgrind remplace les fonctions `malloc` et `free` par les siennes. Je retiens que le résultat d'un use-after-free n'est pas fiable : il peut changer selon l'environnement, et un programme qui « semble marcher » peut quand même être faux.

## 4. `heap_example` : 1 fuite de mémoire

### 4.1 Rappel du programme

`person_new` fait deux `malloc` pour chaque personne : un pour la structure `Person`, un pour le texte du nom. Pour Alice et Bob, il y a donc 4 `malloc`. Pour Bob, le programme libère `bob->name` puis `bob`. Pour Alice, `person_free_partial` fait seulement `free(p)` : elle libère la structure, pas le nom.

### 4.2 L'erreur signalée

> 6 bytes in 1 blocks are definitely lost
> allouée à `heap_example.c:21` (dans `person_new`), appelée depuis `main` à la ligne 51.

### 4.3 Mon explication

- **Type d'erreur** : fuite de mémoire (« definitely lost »), par perte du dernier pointeur.
- **Objet mémoire concerné** : le bloc de 6 octets qui contient `"Alice"` (5 lettres + `'\0'`). La ligne 21 est le `malloc` du nom, et la ligne 51 est l'appel qui crée Alice.
- **Violation de durée de vie** : ce bloc n'est jamais libéré. Son seul pointeur était `alice->name`, rangé dans la structure d'Alice. Quand la structure est libérée, ce pointeur disparaît : plus aucun moyen de retrouver le bloc, donc de le libérer.
- **Les chiffres du résumé** : « 5 allocs, 4 frees ». 5 allocations : 4 de mon programme (2 structures et 2 noms) et 1 autre que je n'ai pas faite. 4 libérations : tout est libéré sauf le nom d'Alice.

## 5. Lien avec ma carte mémoire (tâche 0)

- Dans ma carte, `a` et `b` sont des variables de la **stack** (dans `main`). Le bloc de 5 entiers est sur le **heap**. Valgrind ne parle que du heap : toutes ses erreurs concernent des blocs de `malloc`.
- Mon schéma de la tâche 0 (a et b qui visent le même bloc, puis le bloc libéré avec `b` dangling) correspond exactement aux lignes 38, 42, 44 et 45 de Valgrind.

## 6. Un exemple où une IA s'est trompée

## 6. Un exemple où une IA s'est trompée

IA utilisée : Gemini. Sa réponse brute est dans `analysis/ia_valgrind_raw.md`.

Ce que l'IA a affirmé pour `aliasing_example.c`, elle liste 2 erreurs : une lecture invalide (ligne 42) et une écriture invalide (ligne 44). Son tableau de synthèse n'a que 2 lignes pour ce programme.
Ce que le rapport montre: Valgrind écrit `ERROR SUMMARY: 3 errors from 3 contexts`. Il signale une lecture invalide ligne 42, une écriture invalide ligne 44 et une **deuxième lecture invalide ligne 45** (relecture de `b[3]`). |
Pourquoi c'est incomplet: L'IA a oublié la ligne 45. C'est aussi un use-after-free : le bloc de 20 octets est libéré à la ligne 38, et `b[3]` est lu après.
Ma correction: Il y a 3 accès invalides au bloc libéré : lignes 42, 44 et 45. |

Autre erreur de l'IA : elle écrit que `b = a` est à la ligne 29. Dans mon fichier, c'est la ligne 34. Un numéro de ligne faux est un problème parce qu'on ne peut plus retrouver le bon endroit dans le code.

## 7. Ce que j'ai retenu

- Valgrind ne trouve pas des bugs « par magie » : chaque message correspond à une vraie mauvaise utilisation de la mémoire, avec un bloc, une taille et des lignes précises.
- Un use-after-free se lit en trois temps : où le bloc a été créé, où il a été libéré, et quel accès l'utilise ensuite.
- Une fuite se produit quand le dernier pointeur vers un bloc disparaît avant le `free`.
- Quand deux pointeurs sont des alias, un seul `free` libère le bloc pour les deux.
- Une IA peut sembler sûre d'elle et se tromper : je la compare toujours au code et au rapport.
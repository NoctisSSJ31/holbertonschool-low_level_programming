# Memory maps : stack, heap et pointeurs en C

## 1. Contexte

- Je travaille sous Ubuntu (WSL) avec le compilateur `gcc`.
- Le Makefile compile avec : `-Wall -Wextra -Werror -pedantic -std=gnu89 -g`.
- J'ai étudié trois programmes fournis par l'école : `stack_example.c`, `aliasing_example.c` et `heap_example.c`.
- Mon but : comprendre où sont rangées les données en mémoire, combien de temps elles existent, et vérifier si une IA explique bien ce que le programme fait vraiment.

### Mots à connaître

- **Stack** : zone de mémoire où chaque fonction reçoit sa place quand elle est appelée (une « frame »). Cette place disparaît quand la fonction se termine.
- **Heap** : zone de mémoire qu'on demande avec `malloc` et qu'on rend avec `free`.
- **Alias** : deux pointeurs qui contiennent la même adresse.
- **Pointeur dangling** : pointeur qui garde l'adresse d'une zone déjà libérée avec `free`.

### Problème de compilation

`aliasing_example.c` ne compile pas avec le Makefile : le flag `-Werror` transforme les avertissements en erreurs. `gcc` repère que `b` est utilisé après `free(a)` (ligne 38 pour le `free`, puis lignes 40, 42, 44 et 45). Le bug est fait exprès.

Pour pouvoir lancer le programme, je l'ai compilé à la main, sans `-Werror` :

```
gcc -Wall -Wextra -pedantic -std=gnu89 -g -o aliasing_example aliasing_example.c
```

## 2. Comment j'ai travaillé et quelles IA j'ai utilisées

- **Gemini** : pour générer une carte mémoire de `stack_example.c`.
- **Claude** : pour m'aider à comprendre les commandes du terminal, lire le code, faire mes calculs et organiser ce fichier.

Prompt envoyé à Gemini :

> Génère une carte mémoire pas à pas de ce programme : stack frames, variables locales, adresses relatives, durée de vie de chaque variable.

Je lui ai donné tout le code de `stack_example.c`, copié depuis VS Code. Sa réponse est gardée sans modification dans `analysis/gemini_stack_raw.md`.

Mes étapes :
1. Compiler et lancer les programmes.
2. Lire le code.
3. Mesurer des adresses dans le terminal et calculer les écarts.
4. Demander une carte à Gemini.
5. Comparer sa réponse avec mes mesures.

Pour moi, une réponse d'IA n'est pas sûre : je la vérifie avec ce que le programme affiche.

## 3. Programme 1 : `stack_example.c`

### 3.1 Ce que fait le programme

- `main` appelle `walk_stack(0, 3)`.
- `walk_stack` crée une variable `marker` qui vaut `depth * 10`. Elle appelle `dump_frame("enter", depth)`, puis elle s'appelle elle-même avec `depth + 1` (tant que `depth < 3`), puis elle appelle `dump_frame("exit", depth)`.
- `dump_frame` crée `local_int`, `local_buf[16]` et `p_local` (qui contient `&local_int`), puis affiche leurs adresses.

### 3.2 Variables et durée de vie

| Variable | Dans quelle fonction | Où | Valeur | Combien de temps elle existe |
|---|---|---|---|---|
| `marker` | `walk_stack` | stack | 0, 10, 20, 30 | pendant tout l'appel de `walk_stack`, jusqu'à son `return` |
| `local_int` | `dump_frame` | stack | 100 à 103 | seulement pendant un appel de `dump_frame` |
| `local_buf` | `dump_frame` | stack | `'A'` à `'D'` | seulement pendant un appel de `dump_frame` |
| `p_local` | `dump_frame` | stack | `&local_int` | seulement pendant un appel de `dump_frame` |

**Pourquoi `marker` vit plus longtemps :** `walk_stack(0)` appelle `walk_stack(1)`, mais elle n'a pas fini : elle attend. Son `marker` reste donc en mémoire pendant toute la descente et toute la remontée. On le voit dans le terminal : à `[exit] depth=0`, `marker` vaut encore 0 à la même adresse. Par contre, `dump_frame` affiche puis fait `return` tout de suite : sa `local_int` n'existe plus après.

### 3.3 Mes mesures

**1re exécution**

Adresses d'une même exécution :

| depth | `&marker` | `&local_int` (à `enter`) |
|---|---|---|
| 0 | `0x7fff7764d164` | `0x7fff7764d114` |
| 1 | `0x7fff7764d134` | `0x7fff7764d0e4` |
| 2 | `0x7fff7764d104` | `0x7fff7764d0b4` |
| 3 | `0x7fff7764d0d4` | `0x7fff7764d084` |

Calculs dans le terminal :

```
echo $((0x7fff7764d164 - 0x7fff7764d134))   # 48
echo $((0x7fff7764d164 - 0x7fff7764d114))   # 80
echo $((0x7fff7764d120 - 0x7fff7764d114))   # 12
```

**2e exécution (après un redémarrage du PC)**

Les adresses sont différentes, par exemple `&marker` à depth=0 : `0x7ffeb7246b34`. Voici les mêmes calculs avec les adresses de cette exécution :

```
echo $((0x7ffeb7246b34 - 0x7ffeb7246b04))   # 48
echo $((0x7ffeb7246b34 - 0x7ffeb7246ae4))   # 80
echo $((0x7ffeb7246af0 - 0x7ffeb7246ae4))   # 12
```

Les adresses ont changé, mais j'ai retrouvé exactement les mêmes écarts : 48, 80 et 12 octets.

Ce que j'ai compris :

1. **Les adresses diminuent** à chaque niveau, de 48 octets. C'est la place prise par un niveau de `walk_stack`.
2. **À `enter` et `exit`, `dump_frame` a la même adresse.** Ce sont deux appels différents qui retombent au même endroit. Ce n'est pas la même variable qui est restée.
3. **Les adresses changent à chaque lancement du programme**, car le système les décale exprès (c'est une protection, qu'on appelle ASLR). Mais les écarts (48, 80, 12) restent les mêmes. C'est pour ça que je compare des écarts, pas des adresses.
4. Dans `dump_frame`, `local_buf` est à une adresse plus haute que `local_int` (12 octets d'écart).

### 3.4 Schéma de la stack

Position de chaque variable par rapport à `marker` de `walk_stack(0)` (pris comme point 0) :

```
adresses hautes
  main
  0x00   marker de walk_stack(0)   valeur 0
  -0x30  marker de walk_stack(1)   valeur 10
  -0x60  marker de walk_stack(2)   valeur 20
  -0x90  marker de walk_stack(3)   valeur 30
adresses basses

Pendant le premier appel de dump_frame (depth=0) :
  -0x44  local_buf
  -0x50  local_int
```

## 4. Programme 2 : `aliasing_example.c`

### 4.1 Ce que fait le programme

- `make_numbers(5)` demande avec `malloc` un bloc du heap pour 5 entiers (5 × 4 = 20 octets) et le remplit avec `i * 11` : 0, 11, 22, 33, 44. Elle renvoie l'adresse du bloc.
- `a`, `b` et `n` sont des variables locales de `main`, donc sur la **stack**. Le bloc de 5 entiers est sur le **heap**.
- `b = a;` copie l'**adresse** (pas le contenu) : `a` et `b` visent le même bloc. Ce sont des alias.
- `free(a)` libère ce bloc. `b` garde l'ancienne adresse : il est dangling.
- Ensuite, le programme lit `b[2]` et écrit dans `b[3]` alors que le bloc est libéré.

### 4.2 Ce que le programme affiche

```
a=0x597d066ba420 b=0x597d066ba420 a[2]=22 b[2]=22
after free(a): b=0x597d066ba420 (dangling)
reading b[2]=-1435067709
wrote b[3]=1234
```

- `a` et `b` ont la même adresse : ils visent le même bloc.
- Un seul `free(a)` libère le bloc pour les deux. Après ça, `b` garde l'adresse mais le bloc n'est plus à nous : `b` est dangling.
- `b[2]` valait 22 avant le `free`, puis une valeur bizarre après. Quand un bloc est libéré, le système peut le réutiliser, donc son contenu n'est plus fiable.
- Écrire dans `b[3]` est dangereux même si le programme ne plante pas : on écrit dans une zone qui n'est plus à nous, et on ne peut pas prévoir le résultat.

### 4.3 Schéma du heap

```
Stack (main)          Heap
a ──────────┐
            ├──────>  [ 0 | 11 | 22 | 33 | 44 ]   valide
b ──────────┘

Après free(a) :
a ──────────┐
            ├──────>  [ bloc libéré ]   n'est plus à nous
b ──────────┘         b est dangling
```

## 5. Programme 3 : `heap_example.c`

Ce que le programme affiche :

```
## 5. Programme 3 (optionnel) : `heap_example.c`

Ce que fait le programme : `person_new` fait deux `malloc` pour chaque personne : un pour la structure `Person`, un pour le texte du nom. Il y a donc 4 `malloc` pour Alice et Bob. `alice` et `bob` sont des pointeurs sur la stack, les blocs sont sur le heap.

Sortie observée :

```
alice=0x606da55f4420 name=0x606da55f4440 age=30
bob=0x606da55f4460 name=0x606da55f4480 age=41
```

La fuite volontaire : pour Bob, le programme libère `bob->name` puis `bob`. Pour Alice, `person_free_partial` ne libère que la structure (`free(p)`), pas `alice->name`. Le bloc du nom d'Alice (« Alice ») n'est jamais libéré : c'est une fuite de mémoire. Après le `free` de la structure, plus aucun pointeur ne permet de retrouver ce bloc.

## 6. Stack et heap : comparaison

| | Stack | Heap |
|---|---|---|
| Adresses vues | commencent par `0x7ff...` | commencent par `0x59...` ou `0x60...` |
| Création | automatique, quand une fonction est appelée | avec `malloc` |
| Fin de vie | quand la fonction fait `return` | avec `free` |
| Qui s'en occupe | le programme, automatiquement | le programmeur |

## 7. Une erreur de l'IA

| | |
|---|---|
| Ce que Gemini a dit | Chaque appel de `walk_stack` prend `0x30` octets (48). Mais ses adresses de `marker` sont `-0x24`, `-0x64`, `-0xA4`, `-0xE4`. |
| Ce que je vérifie | Entre deux de ses adresses : `echo $((0x64 - 0x24))` donne 64. Ma mesure réelle donne 48. |
| Pourquoi c'est faux | Gemini se contredit : sa description dit 48 octets, ses adresses en utilisent 64. |
| Ma correction | Avec un écart de 48 (`0x30`), les `marker` devraient être à `-0x24`, `-0x54`, `-0x84`, `-0xB4`. |

Autre différence : Gemini met `local_buf` sous `local_int`. Dans ma mesure, `local_buf` est au-dessus.

## 8. Ce que j'ai retenu

- Une variable locale existe tant que sa fonction n'a pas fait `return`. C'est pour ça que `marker` reste pendant toute la récursion, et `local_int` non.
- Les adresses changent à chaque lancement du programme, mais pas les écarts.
- Deux pointeurs peuvent viser le même bloc du heap. Après `free(a)`, `b` est dangling : l'utiliser est une erreur.
- Une IA peut paraître sûre d'elle et se tromper : je compare toujours avec ce que le programme affiche.
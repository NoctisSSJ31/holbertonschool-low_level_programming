Principes de la pile d'exécution (x86-64 / ABI System V standard)
Croissance vers les adresses basses : à chaque appel de fonction, le pointeur de pile (RSP) diminue.

Alignement : chaque stack frame est aligné sur 16 octets (convention System V AMD64).

Adresses relatives : on prend comme référence arbitraire l'adresse de base de la frame de main (BASE = 0x7fff_0000_1000, en supposant que la pile décroît de 0x1000 vers des offsets négatifs).

Durée de vie (lifetime) : une variable automatique (int, char[], pointeur) existe uniquement pendant l'exécution de son bloc/appel ; dès que la fonction retourne, sa zone mémoire est libérée (et sera réutilisée ou écrasée par de futurs appels).

Tailles approximatives par frame (64 bits, avec alignement et red zone / padding)
main (depth inexistant) : ~0x0020 octets (32 o) — adresse de référence +0x0000.

walk_stack(depth, max_depth) : contient marker (4 o), paramètres (depth, max_depth), adresse de retour (8 o), RBP sauvegardé (8 o) + alignement → ~0x0030 octets (48 o) par appel.

dump_frame(label, depth) : contient local_buf[16] (16 o), local_int (4 o), p_local (8 o), paramètres (label, depth), adresse de retour + alignement → ~0x0040 octets (64 o) par appel.

Carte mémoire pas à pas
Étape 1 — Entrée dans main()
Pile initialisée autour de +0x0000. Aucune variable locale dans main.

Étape 2 — Appel walk_stack(0, 3) (Frame W0)
Frame W0 allouée à -0x0030.

marker (W0) : adresse relative -0x0024 (ex.), valeur 0 * 10 = 0.

Durée de vie : de l'entrée dans walk_stack(0, 3) jusqu'à la fin de ce même appel walk_stack(0, 3) (après le second dump_frame("exit", 0)).

Étape 3 — Appel dump_frame("enter", 0) (Frame D0_in)
Frame D0_in allouée au-dessus de W0, à -0x0070.

Variables locales de D0_in :

local_buf[16] : -0x0060 à -0x0051 → "A\0..." ('A' + 0).

local_int : -0x0050 → 100 + 0 = 100.

p_local : -0x0048 → pointe vers -0x0050 (&local_int).

Durée de vie : uniquement pendant cet appel dump_frame("enter", 0). Dès le printf terminé et le retour à W0, D0_in est détruite.

Étape 4 — Récursion walk_stack(1, 3) (Frame W1)
Comme 0 < 3, walk_stack(1, 3) est appelée. La zone de D0_in est libérée et réutilisée : W1 démarre à -0x0070.

marker (W1) : adresse relative -0x0064, valeur 1 * 10 = 10 (distinct de marker de W0 à -0x0024 !)

Puis dump_frame("enter", 1) est exécutée (frame temporaire à -0x00B0, avec local_buf[0] = 'B', local_int = 101), puis détruite au retour.

Étape 5 — Récursion walk_stack(2, 3) (Frame W2) et walk_stack(3, 3) (Frame W3)
W2 (base -0x00B0) : marker (W2) à -0x00A4, valeur 20. Passe par dump_frame("enter", 2) ('C', 102), puis frame détruite.

W3 (base -0x00F0) : marker (W3) à -0x00E4, valeur 30. Passe par dump_frame("enter", 3) ('D', 103), puis frame détruite.

Condition depth < max_depth (3 < 3) est fausse : pas d'appel walk_stack(4, 3).

Étape 6 — Dépilement (unwinding) : dump_frame("exit", ...) et retours successifs
Dans W3 : appel dump_frame("exit", 3) (nouvelle frame à -0x0130, local_int = 103, local_buf[0] = 'D'), puis détruite. marker (W3) vaut toujours 30. W3 retourne à W2.

Dans W2 : appel dump_frame("exit", 2) (frame à -0x00F0, réutilisant l'espace de W3, local_int = 102, local_buf[0] = 'C'), puis détruite. marker (W2) vaut 20. W2 retourne à W1.

Dans W1 : appel dump_frame("exit", 1) (frame à -0x00B0, local_int = 101, local_buf[0] = 'B'), puis détruite. marker (W1) vaut 10. W1 retourne à W0.

Dans W0 : appel dump_frame("exit", 0) (frame à -0x0070, local_int = 100, local_buf[0] = 'A'), puis détruite. marker (W0) vaut 0. W0 retourne à main.

Étape 7 — Fin de main()
Toutes les frames W0..W3 et D* ont été dépiler/libérées ; main retourne 0.

Récapitulatif des variables et de leur durée de vie
Variable	Fonction	Adresse relative (ex.)	Valeur(s)	Durée de vie
marker	walk_stack (appel d)	-0x0024 (d=0), -0x0064 (d=1), -0x00A4 (d=2), -0x00E4 (d=3)	0, 10, 20, 30	Pendant tout l'appel walk_stack(d, 3) (de l'entrée jusqu'au return de cet appel précis)
local_int	dump_frame	Sur le sommet de pile actif (~-0x0050 pour d=0)	100 + depth (100 à 103)	Uniquement durant un appel de dump_frame (créée à l'entrée, détruite à la sortie)
local_buf[16]	dump_frame	Juste sous local_int (~-0x0060 pour d=0)	['A'+depth, '\0', ...]	Uniquement durant un appel de dump_frame
p_local	dump_frame	Juste au-dessus de local_int (~-0x0048 pour d=0)	&local_int	Uniquement durant un appel de dump_frame
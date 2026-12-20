# Simulateur d'entrepot logistique — projet de fin de semestre 2026

Simulation en C d'un entrepot robotise : lecture d'un scenario (carte, produits,
robots, commandes), affectation des commandes, trajets a sens unique avec
raccourcis, deplacements sans collision, batterie et recharge, verificateur
independant, historique, affichage ANSI interactif et mode sans affichage.
Niveaux 1 et 2 realises.

## Compilation

Prerequis : `gcc` et `make` (Linux, macOS, WSL, ou MSYS2/MinGW sous Windows).

```sh
make          # compile ./entrepot (simulateur) et ./generateur
make test     # compile et lance le programme de test
make clean    # supprime les fichiers compiles
```

Compilation avec `-std=c11 -Wall -Wextra -Werror` : aucun avertissement.

## Utilisation

Le programme ne prend **aucun argument**. Tous les parametres sont dans
`include/config.h` :

| Constante | Role | Defaut |
|---|---|---|
| `DOSSIER_SCENARIO` | dossier contenant les 4 fichiers | `"scenarios/01_exemple"` |
| `AFFICHAGE_ACTIF` | 1 : interactif, 0 : sans affichage | `1` |
| `GRAINE` | graine passee a `srand` | `42u` |
| `MAX_TICKS` | nombre maximal de ticks | `50000` |
| `DELAI_AFFICHAGE_MS` | vitesse initiale (ms par tick) | `150` |
| `RACCOURCIS` | 0 : regle de base, 1 : raccourcis | `1` |
| `PARKING_EN_STATION` | robots libres gares en station de charge | `1` |

Le jour de la soutenance : changer `DOSSIER_SCENARIO`, puis `make` et `./entrepot`.

Pour un essai rapide sans toucher au fichier :
`make clean && make CFLAGS_EXTRA='-DAFFICHAGE_ACTIF=0 -DDOSSIER_SCENARIO=\"scenarios/04_grand\"'`.

En mode sans affichage, le programme ecrit un rapport, dont la derniere ligne est :

```
SCORE;<score>;terminees=<n>;en_retard=<n>;refusees=<n>;erreurs=<n>;pannes=<n>;ticks=<n>
```

Un scenario invalide affiche `Erreur : fichier <f>, ligne <n> : <cause>` et
le programme renvoie le code 1. Les evenements (commandes refusees, pannes,
erreurs du verificateur...) sont ecrits dans `simulation.log`.

## Commandes interactives

Le programme demarre **en pause** sur l'etat initial. En pause, taper une
commande puis Entree :

| Commande | Effet |
|---|---|
| `Entree` ou `n` | avancer d'un tick (pas a pas) |
| `c` | lecture continue |
| `a N` | avancer de N ticks |
| `v MS` | vitesse : MS millisecondes par tick |
| `r ID` | detail d'un robot (ex. `r R02`) : bac, arrets, trajet... |
| `o ID` | detail d'une commande (ex. `o C0001`) |
| `b` / `f` | historique : reculer / avancer d'un tick (300 derniers ticks) |
| `q` | quitter (le rapport est affiche) |

Pendant la lecture continue : `p` ou espace pour la pause, `+` / `-` pour la
vitesse, `q` pour quitter. Ces touches utilisent POSIX (Linux, macOS, WSL) ou
`conio.h` (MinGW). Sur un autre systeme, utiliser `a N`.

### Lancement par double-clic (Linux)

Apres `make`, on peut aussi double-cliquer sur `entrepot` ou `generateur` dans
l'explorateur de fichiers : le programme s'ouvre tout seul dans un terminal plein
ecran (module `lancement.c`), et le terminal attend Entree avant de se fermer.
Lance sans argument, `generateur` demande ses parametres au clavier et cree le
dossier du scenario. Depuis un terminal, ou avec une redirection
(`./entrepot > rapport.txt`), rien ne change. Le `Makefile` produit pour cela
des executables non PIE sous Linux (`-no-pie`).

### Affichage (tableau de bord)

L'ecran est un tableau de bord : en-tete (scenario, tick, etat LECTURE / PAUSE /
HISTORIQUE / TERMINEE), indicateurs (progression des commandes, score,
verificateur, pannes, distance), carte en couleurs a gauche, et a droite les
panneaux FLOTTE (un robot par ligne, barre de batterie), STATIONS (robot present,
file de 3 places) et JOURNAL. Le resultat de `r ID` / `o ID` s'affiche dans INFO.

Couleur de fond des robots sur la carte et dans la flotte : gris libre, vert en
mission, jaune en attente de station, cyan en charge, rouge en panne. Le caractere
affiche (0, 1, 2...) est donne dans la flotte ; un `•` apres lui signale un robot
qui porte des produits.

La mise en page s'adapte a la largeur du terminal (cases de 2 ou 1 caractere,
panneaux a cote ou sous la carte) : mettre le terminal en plein ecran. Le scenario
de reference tient en 120 colonnes. L'ecran est construit en memoire puis ecrit
d'un coup, il ne scintille pas.

| Constante (`config.h`) | Role | Defaut |
|---|---|---|
| `AFFICHAGE_UNICODE` | 1 : cadres et fleches Unicode, 0 : ASCII seul | `1` |
| `LARGEUR_TERMINAL` | 0 : detectee, sinon largeur imposee en colonnes | `0` |

Si les cadres s'affichent mal (vieux terminal Windows), compiler avec
`make CFLAGS_EXTRA='-DAFFICHAGE_UNICODE=0'`.

## Generateur de scenarios

```sh
./generateur <dossier> [largeur hauteur robots produits commandes graine]
./generateur scenarios/05_reference 50 20 15 150 500 5
make scenarios   # regenere 02 a 05
```

Le dossier doit exister (le C standard ne sait pas creer de dossier). Les
fichiers produits respectent le format impose ; a graine egale, ils sont
identiques sur tous les systemes.

## Scenarios

| Dossier | Contenu |
|---|---|
| `01_exemple` | fichiers de l'annexe du sujet |
| `02_petit`, `03_moyen`, `04_grand` | generes aux tailles du sujet (a remplacer par les scenarios officiels s'ils sont fournis) |
| `05_reference` | notre scenario de reference : 50 x 20, 15 robots, 150 produits, 500 commandes |
| `erreurs/` | 6 scenarios invalides : fleche incoherente, reference inconnue, ligne mal formee, produit hors etagere, robot sur un mur, dimensions fausses |

Resultats (0 erreur du verificateur partout ; 04_grand en ~2 s) : voir
`docs/architecture.pdf`, section 11, avec et sans raccourcis.

## Organisation du code

```
include/  en-tetes (config.h : parametres ; types.h : enumeres)
src/      un module par responsabilite (voir docs/architecture.pdf)
outils/   generateur.c (programme separe)
tests/    test_main.c (make test)
docs/     architecture.pdf (+ sources : markdown, schema graphviz)
scenarios/
```

Structures ecrites par l'equipe : `liste` (simple), `liste_triee`,
`liste_double`, `pile`, `file` (generiques, `void*`), et `carte` (tableau 2D
dynamique).

## Tests

`make test` verifie : les listes (ajout, insertion triee et stabilite,
suppression, recherche, liberation), la pile, la file, la liste double, la
lecture du scenario d'exemple et le refus des 6 scenarios invalides, le trajet
de l'exemple du sujet (13 deplacements), le verificateur (deplacement interdit,
collision), l'historique limite a 300 ticks et le determinisme.

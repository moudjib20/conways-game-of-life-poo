# Jeu de la vie de Conway (POO, C++)

Implémentation orientée objet en C++17 du jeu de la vie de John Conway, avec
trois modes d'affichage : **console** (écriture des itérations dans des fichiers),
**graphique** (SFML) et **terminal** (animation en couleurs).

**Groupe : à compléter** · Binôme : Mustapha et Amine · Enseignante : maryam-cesi

![Mode graphique](docs/images/mode_graphique.png)

## Règles

- Une cellule vivante avec 2 ou 3 voisines vivantes reste vivante, sinon elle meurt.
- Une cellule morte avec exactement 3 voisines vivantes devient vivante.
- Grille torique par défaut : le bord gauche touche le bord droit, le haut touche le bas
  (option `--non-torique` pour des bords « morts »).
- Extension : les cellules **obstacles** gardent leur état (vivant ou mort) pour toujours.
- Extension : sur les grandes grilles (à partir de 40 000 cellules), chaque génération est
  calculée en **parallèle** avec `std::thread` (environ 3,4 fois plus rapide sur 4 cœurs
  pour une grille 1000 x 1000).

## Fichier d'entrée

Première ligne : nombre de lignes puis nombre de colonnes. Ensuite une valeur par cellule :

| Valeur | Cellule |
|--------|---------|
| `0` | morte |
| `1` | vivante |
| `2` | obstacle mort |
| `3` | obstacle vivant |

```
5 5
0 0 0 0 0
0 0 1 0 0
0 0 1 0 0
0 0 1 0 0
0 0 0 0 0
```

Des exemples sont dans `exemples/`.

## Compilation

### Avec CMake (recommandé)

```
cmake -S . -B build
cmake --build build
```

Le mode graphique est compilé automatiquement si **SFML 2.5 ou 2.6** est trouvé
(`sudo apt install libsfml-dev` sous Linux, ou SFML 2.6 MinGW sous Windows avec
`-DSFML_DIR=<chemin>/lib/cmake/SFML`). Sans SFML, le programme se compile quand même
avec les modes console et terminal.

### Avec g++ directement

Sans SFML :

```
g++ -std=c++17 -Iinclude src/main.cpp src/CellState.cpp src/Rule.cpp src/Grid.cpp src/Game.cpp src/Pattern.cpp src/Menu.cpp src/GridIO.cpp src/Simulation.cpp src/ConsoleRenderer.cpp src/TerminalRenderer.cpp -o game.exe -pthread
```

Avec SFML (mode graphique) :

```
g++ -std=c++17 -DGOL_WITH_SFML -Iinclude src/*.cpp -o game.exe -lsfml-graphics -lsfml-window -lsfml-system -pthread
```

## Utilisation

```
game                                   menu interactif (grille aléatoire ou motifs) dans le terminal
game exemples/glider.txt               mode console : 100 itérations écrites dans exemples/glider_out/
game exemples/glider.txt --iterations 20
game exemples/obstacles.txt --mode graphique --delai 80
game exemples/blinker.txt --mode terminal
```

| Option | Effet |
|--------|-------|
| `--mode console\|graphique\|terminal` | mode d'affichage (défaut : console) |
| `--iterations N` | nombre maximal d'itérations (console et terminal, défaut 100) |
| `--delai MS` | durée d'une itération en millisecondes (défaut 100) |
| `--non-torique` | les bords ne se rejoignent pas |
| `--regle conway\|highlife` | règle de calcul (défaut : conway) |

En mode console, chaque génération `k` est écrite dans `<fichier>_out/iteration_<k>.txt`
au même format que l'entrée. La simulation s'arrête plus tôt si toutes les cellules
meurent ou si la grille ne change plus.

### Commandes du mode graphique

| Touche / souris | Action |
|-----------------|--------|
| Espace | pause / reprise |
| Flèche droite | une génération (en pause) |
| Flèches haut / bas | accélérer / ralentir |
| Clic gauche | ajouter / retirer une cellule vivante |
| Clic droit | ajouter / retirer un obstacle |
| G, B, L, K | placer un glider, un blinker, un vaisseau LWSS, un bloc sous la souris |
| R / C | grille aléatoire / grille vide |
| T | activer / désactiver la grille torique |
| Échap | quitter |

## Conception

| Classe | Rôle |
|--------|------|
| `CellState` | Classe abstraite de l'état d'une cellule ; `AliveState`, `DeadState` et `ObstacleState` en héritent |
| `Cell` | Une case de la grille, qui délègue son comportement à son état |
| `Rule` | Classe abstraite des règles de calcul ; `ConwayRule` (B3/S23) et `HighLifeRule` (B36/S23) |
| `Grid` | Tableau de cellules, compte les voisines, gère le tore, compare deux grilles |
| `Game` | Possède une `Grid` et une `Rule`, calcule la génération suivante (en parallèle sur les grandes grilles), détecte la stabilité |
| `Pattern` | Motifs réutilisables (glider, blinker, lwss, block) posés sur une `Grid` |
| `GridIO` | Lecture / écriture des grilles dans des fichiers texte |
| `Renderer` | Classe abstraite commune à tous les affichages |
| `ConsoleRenderer` | Écrit chaque génération dans le dossier `<fichier>_out` |
| `TerminalRenderer` | Animation colorée dans le terminal |
| `SfmlRenderer` | Fenêtre graphique SFML interactive |
| `Simulation` | Boucle principale, conditions d'arrêt, fonction de vérification `checkIteration` |
| `Menu` | Menu interactif quand aucun fichier n'est donné |

Diagrammes UML (sources PlantUML + images) dans `docs/uml/` :
[classes](docs/uml/diagramme_classes.png),
[séquence](docs/uml/diagramme_sequence.png),
[activité](docs/uml/diagramme_activite.png).

### Notions de POO utilisées

- **Encapsulation** : les cellules sont privées et ne changent que via `setAlive` / `setObstacle`.
- **Composition** : `Game` possède sa `Grid`.
- **Hiérarchie d'états** : `AliveState`, `DeadState` et `ObstacleState` redéfinissent
  `CellState::next()` ; un obstacle se renvoie lui-même et ne change donc jamais. Chaque état
  n'existe qu'une fois en mémoire (patron poids-mouche), une `Cell` ne garde qu'un pointeur.
- **Hiérarchie de règles** indépendante : `Game` utilise une `Rule` via `std::unique_ptr`,
  on change de règle sans toucher à la grille ni aux cellules.
- **Héritage et polymorphisme** : `ConsoleRenderer`, `TerminalRenderer` et `SfmlRenderer`
  redéfinissent les méthodes virtuelles de `Renderer` ; `Simulation` ne connaît que `Renderer`.
- **Principe ouvert/fermé** : ajouter un mode d'affichage ne demande pas de modifier `Simulation`.
- **Méthodes statiques / fabriques** : `Pattern::glider()`, `GridIO::load()`.
- **Surcharge d'opérateurs** : `Grid::operator==` et `operator!=`.
- **const-correctness** et séparation `include/` (déclarations) / `src/` (définitions).

## Tests unitaires

```
cmake --build build && ./build/tests
```

ou sans CMake :

```
g++ -std=c++17 -Iinclude tests/tests.cpp src/CellState.cpp src/Rule.cpp src/Grid.cpp src/Game.cpp src/Pattern.cpp src/GridIO.cpp src/Simulation.cpp src/ConsoleRenderer.cpp -o tests.exe -pthread
./tests.exe
```

22 fonctions de test : règles de Conway et HighLife, états des cellules, calcul parallèle, voisinage, tore et bords non toriques, obstacles,
lecture / écriture de fichiers, détection de stabilité, mode console, et
**`Simulation::checkIteration(initiale, t, attendue)`** qui vérifie la grille obtenue à
l'itération `t` à partir de fichiers (`tests/data/`).

## Structure

```
include/   en-têtes (.h)
src/       implémentations (.cpp) et main.cpp
tests/     tests unitaires et grilles de référence (tests/data)
exemples/  fichiers d'entrée d'exemple
docs/      diagrammes UML et captures
```

# 1) Présentation du projet

Ce projet du groupe 2 simule le Jeu de la vie de Conway en C++17. La grille évolue selon B3/S23 : une cellule vivante survit avec deux ou trois voisines vivantes, et une cellule morte naît avec exactement trois voisines vivantes. Le programme propose une version console et une fenêtre SFML, avec chargement de grilles, génération aléatoire et motifs prédéfinis.

Le mathématicien britannique John Horton Conway a conçu ce jeu, publié en 1970, comme un automate cellulaire sans joueurs. Son intérêt vient de règles locales très simples qui produisent des motifs complexes. La règle utilisée ici est B3/S23 : naissance avec trois voisines vivantes, survie avec deux ou trois.

Par défaut, les cellules hors de la grille sont considérées mortes; l'option `--torus` relie les bords. Les grilles peuvent aussi contenir des obstacles : `2` représente un obstacle mort et `3` un obstacle vivant. À partir de 2500 cellules, `Game::step()` peut répartir les lignes entre plusieurs threads, selon le nombre de cœurs détectés et de lignes (maximum 8).

![Version console : fin d'une exécution avec boards/glider.txt](captures/console-execution.png)

*Figure 1 — Version console (`./game.exe boards/glider.txt`, vitesse lente, limite 10) : en-tête avec la règle, la génération, les cellules vivantes et le maximum, puis le message de fin. Capture réelle (terminal Linux).*

# 2) Environnement de développement

Le projet utilise g++ (C++17) et `make`. Sous Windows, la chaîne utilisée est MinGW-w64 13.1 avec `mingw32-make` et SFML 3.0.2 (archive « GCC 13.1.0 MinGW SEH 64-bit ») ; MSYS2 UCRT64 (`pacman -S mingw-w64-ucrt-x86_64-sfml`) est une autre possibilité. Sous Linux, la vérification finale a été faite avec g++ et SFML 3.0.2 compilé depuis les sources. La cible graphique dépend de SFML 3 (l'API SFML 2 n'est pas compatible). Le [Makefile](../Makefile) active `-Wall -Wextra -pthread` et fournit les cibles console, graphique et tests.

Commandes utilisées :

```text
mingw32-make
mingw32-make test
mingw32-make gui
game.exe boards/glider.txt
game.exe boards/glider.txt --torus
```

Sur GitHub, 19 issues fermées (#1–#10 et #16–#24) suivent les tâches du projet, et 28 pull requests proposent les changements. Par exemple, la PR #39 adopte le format de fichier de l'enseignant et l'absence de rebouclage par défaut; les PR #42 et #45 restructurent les couches puis ajoutent le calcul parallèle. L'issue #19, attribuée à Costifa, demandait la revue des PR et un essai depuis un clone propre. Dans son commentaire de clôture, Costifa rapporte avoir revu les PR #27, #30, #32, #33 et #34, testé les modes et commandes sur un clone Linux, et relève trois points non bloquants. Cette trace est un commentaire d'issue, pas une revue formelle enregistrée sur chaque PR.

![Compilation et tests unitaires](captures/make-test.png)

*Figure 2 — `make clean && make && make test` : compilation sans avertissement et `All tests passed.` (48 tests). Capture réelle sous Linux ; la commande Windows équivalente est `mingw32-make test`.*

# 3) Conception et architecture

Le code est organisé en trois couches. La présentation contient `CommandLine`, `Menu`, `ConsoleView`, `SettingsScreen` et `Renderer`. Le métier contient notamment `Game`, `Grid`, `Cell`, `Rule`, `Simulation`, `GameFactory`, `Pattern` et `BoardConverter`. Les données contiennent `BoardFile`, `BoardData` et `IterationFiles`.

La dépendance va de la présentation vers le métier, puis vers les données. Le métier **n'est pas indépendant** de la couche données : `GameFactory` appelle `BoardFile::read` et `IterationFiles::folderFor`, `Simulation` possède un `IterationFiles` pour écrire les générations, et `BoardConverter` convertit `Grid` ↔ `BoardData`. En revanche, le métier n'inclut jamais la présentation (ni console, ni SFML), et la couche données n'inclut pas le métier.

Les diagrammes sont disponibles dans [class-diagram.md](class-diagram.md), [sequence-diagram.md](sequence-diagram.md), [activity-diagram.md](activity-diagram.md) et [uml/](uml/). Le diagramme de classes représente les associations principales, dont `Simulation` vers `BoardConverter`. La séquence décrit une génération : `Simulation` conserve la grille précédente, appelle `Game::step()`, sauvegarde éventuellement le résultat, puis détermine l'état. À partir de 2500 cellules, `Game` choisit un nombre de threads limité par le matériel, le nombre de lignes et un maximum de 8; avec un seul thread, le calcul reste sur le thread appelant. Deux diagrammes d'activité décrivent les deux programmes : `activity-console.png` (arguments ou menu, lecture du fichier, boucle de simulation avec fichiers d'itération) et `activity-gui.png` (écran de réglages SFML 3, erreurs de fichier, boucle de la fenêtre, pause, modification de la grille et arrêts).

![Diagramme de classes de la couche métier](uml/class-diagram-metier.png)

*Figure 3 — Diagramme de classes de la couche métier, dont les dépendances `Simulation` → `BoardConverter` et `GameFactory` → `IterationFiles`.*

Les sources éditables de tous les diagrammes sont dans [uml/src/](uml/src/) : chaque PNG est régénéré par `uml/src/build.sh` (Node.js + Playwright). PlantUML n'a pas pu être exécuté dans l'environnement de production des diagrammes ; les sources sont des fichiers texte (HTML/JavaScript) qui décrivent les éléments UML.

## Diagrammes UML

| Diagramme | Fichier | Explications |
|-----------|---------|--------------|
| Classes, couche métier | [class-diagram-metier.png](uml/class-diagram-metier.png) | [class-diagram.md](class-diagram.md) |
| Classes, présentation et données | [class-diagram-presentation-donnees.png](uml/class-diagram-presentation-donnees.png) | [class-diagram.md](class-diagram.md) |
| Séquence 1 : une génération (multithread) | [sequence-1-generation.png](uml/sequence-1-generation.png) | [sequence-diagram.md](sequence-diagram.md) |
| Séquence 2 : démarrage avec un fichier | [sequence-2-start-with-file.png](uml/sequence-2-start-with-file.png) | [sequence-diagram.md](sequence-diagram.md) |
| Séquence 3 : clic dans la fenêtre | [sequence-3-gui-click.png](uml/sequence-3-gui-click.png) | [sequence-diagram.md](sequence-diagram.md) |
| Activité : version console | [activity-console.png](uml/activity-console.png) | [activity-diagram.md](activity-diagram.md) |
| Activité : version GUI | [activity-gui.png](uml/activity-gui.png) | [activity-diagram.md](activity-diagram.md) |

## Vérification UML / code

Chaque diagramme a été comparé aux en-têtes de `include/` et aux fichiers `src/`. Corrections faites :

| Diagramme | Problème trouvé | Correction |
|-----------|-----------------|------------|
| Activité console | Le choix du dossier de sortie était dans la couche présentation | Action `GameFactory::outputFolder` dans la couche métier |
| Activité console | « Bords reliés ? » semblait posé dans tous les cas après la création du `Game` | Décision : seulement en mode 3 du menu (`chooseWrap` puis `setWrap`) |
| Activité console | Pas de cas « entrée fermée » ni « dossier impossible à créer » ; « option inconnue » trop restrictif | Notes `InputClosed` (code 0) et `runtime_error` (code 1), garde « argument invalide » |
| Activité GUI | N'existait pas | Nouveau diagramme `activity-gui.png` |
| Séquence 1 | Le calcul multithread de `Game::step()` n'était pas montré ; l'appel `grid_.isAlive(r, c)` manquait | `threadCount`, fragment `alt`, création des `std::thread`, fragment `par`, `join()`, cadre `sd computeRows` |
| Séquence 1 | Écriture des itérations résumée en un seul message | `BoardConverter::toData`, `IterationFiles::write` → `BoardFile::write` |
| Séquence 3 | La note ne disait pas que `LimitReached` reste | Note complétée |
| Classes métier | Dépendances manquantes | `Simulation` → `BoardConverter` (`toData`), `GameFactory` → `IterationFiles` (`folderFor`) |
| Classes présentation | Ancienne valeur par défaut de `GuiSettings::maxGenerations` | `= 30` (valeur par défaut demandée) |
| Classes présentation/données | Dépendance `GameFactory` → `IterationFiles` absente ; valeur par défaut de `label(..., color)` absente | Dépendance « use » `folderFor()` ajoutée, `color : sf::Color = (230, 230, 230)` |
| Séquence 2 | `outputFolder` ne montrait pas l'appel à `IterationFiles::folderFor` | Note ajoutée |
| Séquence 3 | Le test `isObstacle(r, c)` du clic gauche manquait | Message `isObstacle` ajouté avant `isAlive` |

Sans changement après vérification : diagramme d'architecture. Les valeurs de `GameSettings` dans le diagramme métier sont bien `rows = 20` et `cols = 40`, comme dans `GameSettings.h`. Les attributs et méthodes des en-têtes ont tous été retrouvés dans les diagrammes de classes (seuls les destructeurs virtuels `~Rule()` et `~CellState()` ne sont pas dessinés).


# 4) Implémentation

Les fichiers sont répartis dans `include/` et `src/` selon les trois couches. `Grid` contient un vecteur de vecteurs de `Cell`; `Game` possède la grille et une règle; `Simulation` gère les arrêts (extinction, stabilité ou limite) et, en console, l'écriture des itérations. Les données de cellule sont représentées par des objets d'état partagés plutôt que par un simple booléen.

L'encapsulation est illustrée par l'état privé de `Cell`, modifié au moyen de ses méthodes. L'héritage et les classes abstraites apparaissent dans la stratégie de règle :

```cpp
class Rule {
public:
    virtual bool nextState(bool alive, int neighbors) const = 0;
};

class ClassicRule : public Rule {
public:
    bool nextState(bool alive, int neighbors) const override;
};
```

La polymorphie est utilisée lors de l'appel à l'état réel d'une cellule :

```cpp
bool Cell::isAlive() const { return state_->isAlive(); }
```

`Game` compose une `Grid` et un `std::unique_ptr<Rule>`. `Grid::operator==` est surchargé pour comparer les grilles, notamment afin de détecter un état stable. Pour les grandes grilles, chaque thread lit la grille courante et écrit dans une plage distincte de lignes de la grille suivante; tous les threads sont joints avant le remplacement de la grille courante.

# 5) Fonctionnement et tests

En console, `game.exe boards/glider.txt` charge le fichier dont le chemin est `argv[1]` dans cette commande; le parseur parcourt les arguments à partir de `argv[1]` et reconnaît aussi `--torus`. Un second fichier ou une option inconnue déclenche une erreur. Sans argument, le menu propose les modes aléatoire, motifs ou fichier. Le programme demande ensuite la vitesse et la limite de générations.

Un fichier commence par `rows cols`, puis contient une ligne par rangée et une valeur par cellule, séparées par des espaces. Les grilles normales utilisent `0` et `1`; les grilles avec obstacles utilisent aussi `2` et `3`. Pour un fichier nommé `boards/glider.txt`, la console crée `glider_out/` dans le répertoire courant et écrit `iteration_0.txt` (grille initiale), puis une `iteration_N.txt` après chaque génération calculée. Les fichiers de la précédente exécution dont le nom commence par `iteration_` sont retirés au démarrage.

La version graphique ouvre un écran de réglages, puis affiche la grille. Le nombre maximal de générations vaut **30 par défaut** sur cet écran (modifiable de 10 à 5000) ; il ne faut pas le confondre avec la vitesse « Fast 30 ms ». Le code traite le clic gauche (sans effet sur un obstacle), le clic droit pour les obstacles, les touches `1` à `5` pour placer des motifs, Espace pour pause/reprise, `R` pour remplir aléatoirement, `C` pour effacer et Haut/Bas pour modifier la vitesse. Lors de la vérification finale sous Linux (SFML 3.0.2, Xvfb), `make gui` a réussi et les essais suivants ont été faits : valeur par défaut 30 puis arrêt `[LIMIT REACHED]` à la génération 30, bornes de la limite (trois clics sur −10 donnent 10, pas moins), clic gauche (cellule vivante), clic droit (obstacle, affiché en rouge), clic gauche sans effet sur un obstacle, touche `1` (planeur), `R`, `C`, Haut/Bas (50 ms puis 200 ms), Espace (`[PAUSED]`, la génération ne change plus, puis reprise). Les touches `2` à `5` n'ont pas été essayées une par une.

Les 48 fonctions de test couvrent les règles, les voisins et bords, les motifs, les obstacles, l'import/export (fichier absent, fichier vide, dimensions invalides, lignes manquantes ou en trop, valeurs invalides, écriture impossible), `Simulation` (grille vide, stable, limite, limite invalide), `GameFactory`, la ligne de commande et une grande grille calculée en parallèle et comparée au calcul sur un seul thread. `runAndCompare` prend les grilles initiale et attendue, un nombre d'itérations et une règle, puis compare le résultat du vrai `Game`. `make test` affiche `All tests passed.` (figure 2). Les tests ont aussi été exécutés avec AddressSanitizer + UndefinedBehaviorSanitizer et avec ThreadSanitizer (g++ sous Linux, 4 cœurs, donc avec le calcul parallèle réellement exécuté) : aucune erreur signalée.

`BoardFile::read` signale les erreurs par des exceptions; la console les affiche avec le préfixe `Error:` et retourne le code 1. Messages réellement affichés :

![Erreurs de fichiers en console](captures/console-erreurs-fichiers.png)

*Figure 4 — Fichier absent, fichier vide, dimensions invalides, lignes manquantes, ligne en trop, ligne incomplète, valeur invalide : chaque cas affiche `Error: ...` et retourne le code 1.*

![Menu de la console](captures/console-menu.png)

*Figure 5 — Menu de la version console lancée sans argument.*

![Écran de réglages SFML](captures/gui-reglages.png)

*Figure 6 — Écran de réglages de la version graphique, valeurs par défaut (limite 30 générations, vitesse 100 ms).*

![Erreur de fichier dans l'écran de réglages](captures/gui-reglages-erreur.png)

*Figure 7 — Chemin de fichier incorrect : l'erreur s'affiche en rouge et le joueur peut corriger le chemin.*

![Fenêtre de jeu à la limite](captures/gui-jeu-limite.png)

*Figure 8 — Fenêtre de jeu après 30 générations. Le bandeau gris reproduit le titre réel de la fenêtre (lu avec `xdotool`), car l'écran virtuel utilisé pour la capture n'affiche pas de barre de titre.*

![Fichiers d'itération](captures/console-fichiers-iteration.png)

*Figure 9 — Dossier `glider_out/` après l'exécution de la figure 1 : `iteration_0.txt` à `iteration_10.txt`, au même format que le fichier d'entrée.*

## Nombre maximal de générations : console et GUI

| | Console | GUI |
|---|---------|-----|
| Où | `Menu::chooseMaxGenerations()` | `GuiSettings::maxGenerations` (`SettingsScreen.h`), ligne « Max generations » |
| Valeur par défaut | aucune (question obligatoire) | **30** |
| Bornes | 10 à 5000 (`askNumber`) | 10 à 5000 (`numberRow`, `std::clamp`), boutons −100, −10, +10, +100 |
| Transmission | `Simulation(game, maxGenerations, dossier)` dans `main.cpp` | `Simulation(game, settings.maxGenerations)` dans `main_gui.cpp` |

`Simulation::updateState` passe à `LimitReached` quand `generation ≥ maxGenerations` (après les tests Extinct et Stable).
Le nombre de générations n'a rien à voir avec la vitesse : `delayMs` vaut 300, 100 ou 30 ms (bouton « Fast 30 ms »).
Vérifié en lançant `game_gui.exe` (SFML 3.0.2) sans rien changer : le titre affiche `Gen 30 … [LIMIT REACHED]` (figure 8).

## Conditions d'arrêt

| État | Condition (`Simulation::updateState`) | Console | GUI |
|------|----------------------------------------|---------|-----|
| `Extinct` | plus aucune cellule vivante | fin du programme | titre `[EMPTY]`, la fenêtre reste ouverte |
| `Stable` | grille identique à la génération précédente | fin du programme | titre `[STABLE]` |
| `LimitReached` | `generation ≥ maxGenerations` | fin du programme | titre `[LIMIT REACHED]` |

En GUI, `gridChanged()` remet `Stable` et `Extinct` à `Running` quand le joueur modifie la grille ; `LimitReached` reste définitif.
Remarque : `Stable` ne détecte qu'une grille fixe ; un oscillateur (clignotant, crapaud…) continue jusqu'à la limite.

# 6) Bilan

Le format de fichier a dû être aligné sur celui de l'enseignant : dimensions en première ligne, puis valeurs `0` et `1` (les valeurs `2` et `3` servent aux obstacles). Le comportement des bords a aussi été fixé sans rebouclage par défaut, avec le tore comme option. Sous Windows/MSYS2, la commande de construction utilisée est `mingw32-make`. Enfin, la séparation en trois couches a révélé un couplage à documenter honnêtement : `Simulation` et `GameFactory` appellent directement des composants de la couche données.

Limites connues : `Stable` ne détecte que les grilles fixes (un oscillateur va jusqu'à la limite) ; le chemin saisi dans le menu console ne peut pas contenir d'espace (lecture avec `cin >>`) ; la version graphique n'écrit pas de fichiers d'itération.

Améliorations possibles : réduire le couplage direct du métier avec la couche données (par exemple une interface de sauvegarde injectée dans `Simulation`), et détecter les oscillateurs en gardant plusieurs générations précédentes.

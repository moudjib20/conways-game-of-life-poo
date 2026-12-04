# Diagrammes d'activité

Le projet a deux programmes, donc deux diagrammes d'activité :

| Diagramme | Programme | Fichiers représentés |
|-----------|-----------|----------------------|
| [activity-console.png](uml/activity-console.png) | `game.exe` (console) | `main.cpp`, `CommandLine`, `Menu`, `ConsoleView`, `GameFactory`, `Simulation`, `BoardFile`, `IterationFiles` |
| [activity-gui.png](uml/activity-gui.png) | `game_gui.exe` (fenêtre SFML 3) | `main_gui.cpp`, `CommandLine`, `SettingsScreen`, `Renderer`, `GameFactory`, `Simulation`, `BoardFile` |

Notation UML : nœud initial (disque noir), actions (rectangles arrondis), nœuds de décision et de fusion
(losanges) avec des gardes entre crochets, nœuds finaux (disque cerclé), notes (coin replié).
Les couloirs (swimlanes) sont le joueur et les trois couches : présentation, métier, données.
Une flèche en pointillés entre le joueur et la fenêtre représente des événements (clics, touches), pas un flot de contrôle.

## 1. Version console (`game.exe`)

![Diagramme d'activité console](uml/activity-console.png)

1. `CommandLine::parse` lit les arguments. Une option inconnue ou un deuxième fichier lève `std::invalid_argument` :
   `main` affiche « Error: … » et renvoie le code 1.
2. **Sans argument**, `Menu::chooseMode` demande le mode : 1 aléatoire, 2 motifs, 3 fichier.
   - Modes 1 et 2 : `Menu::chooseSize` (5-50 lignes, 5-80 colonnes) puis `Menu::chooseWrap` (o/n).
   - Mode 3 : `Menu::chooseFilePath`. Si le fichier est faux, le menu affiche l'erreur et redemande le chemin.
     La question « bords reliés ? » n'est posée qu'une fois le fichier correct (`game.grid().setWrap(wrap)`).
3. **Avec un fichier en argument**, `settings` reçoit le mode File, le chemin et `wrap = --torus`.
   Un fichier faux arrête le programme (« Error: … », code 1). Aucune question sur les bords n'est posée.
4. `GameFactory::create(settings)` (métier) construit la grille : `randomize(0.3)`, `placePatterns`, ou
   `BoardFile::read` (données) puis `BoardConverter::toGrid`. Il crée ensuite `Game(grille, ClassicRule)`.
5. `Menu::chooseDelayMs` (300, 100 ou 30 ms) puis `Menu::chooseMaxGenerations` (10 à 5000, pas de valeur par défaut).
6. `GameFactory::outputFolder` (métier) choisit le dossier : `<nom>_out`, `random_out` ou `patterns_out`.
   `Simulation(game, max, dossier)` crée le dossier, efface les anciens `iteration_*.txt` et écrit `iteration_0.txt`.
7. Boucle : `ConsoleView::show`, puis tant que `isRunning()` : `sleep_for(delayMs)`, `Simulation::step()`
   (génération suivante, puis `iteration_N.txt` via `IterationFiles::write` → `BoardFile::write`), puis `updateState`.
8. Arrêt : `Extinct` (plus de cellule vivante), `Stable` (grille identique à la précédente) ou `LimitReached`
   (génération ≥ maximum). `ConsoleView::printEnd` affiche la raison, le maximum de cellules vivantes et le dossier.

À chaque question, si l'entrée est fermée (Ctrl+D / Ctrl+Z), `InputClosed` est levée et `main` s'arrête proprement (code 0).

## 2. Version graphique (`game_gui.exe`, SFML 3)

![Diagramme d'activité GUI](uml/activity-gui.png)

1. **Lancement** : `CommandLine::parse` (même classe que la console). Argument invalide → « Error: … », code 1.
2. **Réglages par défaut** (`GuiSettings`) : Random, 20 × 40, sans wrap, 100 ms, **30 générations**.
   Un fichier en argument pré-remplit l'écran (mode File, chemin, wrap = `--torus`) ; le joueur valide quand même.
3. **Écran des paramètres** (`SettingsScreen::run`) : la boucle lit les événements (`pollEvent`), puis teste
   `startRequested_`, puis dessine (`draw`). Le joueur :
   - choisit le mode **Random**, **Patterns** ou **File** ;
   - en mode File, clique dans la zone « Board file » et tape le chemin (`typeChar`, Backspace efface) ;
   - règle Rows / Columns (5-50 / 5-80, désactivés en mode File), **Wrap** (No / Yes),
     **Speed** (300 / 100 / 30 ms) et **Max generations** (±10, ±100, bornes 10-5000) ;
   - valide avec **PLAY** ou **Entrée** (`startRequested_ = true`). Fermer la fenêtre quitte le programme (code 0).
4. **Création** : `tryStart()` appelle `GameFactory::create(settings.game)`. Si le fichier est absent ou incorrect,
   `BoardFile::read` lève `std::runtime_error` ; le message s'affiche en rouge sur le même écran et le joueur peut corriger.
5. Si tout est correct : `Game(grille, ClassicRule)` est renvoyé, la fenêtre des réglages se ferme et `main_gui`
   crée `Simulation(game, settings.maxGenerations)` **sans dossier de sortie** (pas de fichiers d'itération en GUI).
6. **Affichage** : la taille des cases passe de 25 à 5 pixels si besoin (fenêtre ≤ 1200 × 750), puis `Renderer` ouvre la fenêtre.
7. **Boucle de jeu** (tant que `renderer.isOpen()`) :
   - `Renderer::pollEvents(grid)` : Espace = pause / reprise, ↑ / ↓ = délai ÷ 2 / × 2 (10-1000 ms), fermeture ;
     clic gauche (cellule), clic droit (obstacle), R (aléatoire), C (vider), 1-5 (motif) modifient la grille ;
   - si la grille a changé : `Simulation::gridChanged()` (Stable / Extinct redeviennent Running, LimitReached reste) ;
   - si pas en pause, `isRunning()` et délai écoulé : `Simulation::step()` (calcul multithread sur les grandes grilles) ;
   - `setTitle` (génération, vivantes, max vivantes, délai, `[PAUSED]`, `[STABLE]`, `[EMPTY]` ou `[LIMIT REACHED]`) puis `draw`.
8. **Arrêt** : à `Stable`, `Extinct` ou `LimitReached`, `step()` n'est plus appelé mais la fenêtre reste ouverte.
   Le programme se termine quand le joueur ferme la fenêtre (code 0).

## 3. Différences entre les deux versions

| Point | Console (`game.exe`) | GUI (`game_gui.exe`) |
|-------|----------------------|----------------------|
| Saisie des réglages | Questions dans le terminal (`Menu`) | Écran `SettingsScreen` (souris, clavier) |
| Max générations | Demandé à chaque fois, 10-5000, pas de défaut | **30 par défaut**, modifiable de 10 à 5000 (±10 / ±100) |
| Vitesse | 300 / 100 / 30 ms | 300 / 100 / 30 ms, puis ↑ / ↓ pendant le jeu (10-1000 ms) |
| Fichier faux | Mode 3 : on redemande ; en argument : code 1 | Message rouge sur l'écran, le joueur corrige |
| Bords reliés (fichier) | Demandé après lecture (mode 3), `--torus` en argument | Bouton Wrap, `--torus` pré-remplit le bouton |
| Fichiers d'itération | Toujours (`<nom>_out/`, `random_out/`, `patterns_out/`) | Aucun |
| Fin de partie | Le programme s'arrête à Extinct / Stable / LimitReached | Le calcul s'arrête, la fenêtre reste ouverte |
| Modification de la grille | Impossible | Clics, R, C, 1-5 ; relance Stable / Extinct |

Les deux versions utilisent les mêmes classes métier (`GameFactory`, `Simulation`, `Game`) et les mêmes conditions d'arrêt.
Le nombre maximal de générations (`maxGenerations`) et la vitesse (`delayMs`, en millisecondes) sont deux réglages distincts.

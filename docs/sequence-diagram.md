# Diagrammes de séquence

## 1. Une génération dans la boucle console (`Simulation::step()`, calcul multithread)

![Séquence 1](uml/sequence-1-generation.png)

`main` affiche la grille (`ConsoleView::show`), puis à chaque tour : `sleep_for(delayMs)` et `Simulation::step()`.
`Simulation` garde une copie de la grille (`before`) et appelle `Game::step()` :

1. `updateMaxAlive()`, puis création de `next`, copie de `grid_` (même taille, même wrap, mêmes obstacles).
2. `threadCount(rows, cols)` : 1 thread si la grille a moins de 2500 cellules, sinon `min(cœurs, rows, 8)`.
3. **1 thread** : `computeRows(next, 0, rows)` dans le thread principal.
   **Plusieurs threads** : `Game` crée un `std::thread` par bloc de lignes `[first, end)`, chacun exécute
   `computeRows(next, first, end)` **en parallèle** (fragment `par`), puis `Game` attend chaque thread avec `join()`.
   Chaque thread lit seulement `grid_` (const) et écrit seulement ses propres lignes de `next` : aucun verrou n'est nécessaire.
4. `grid_ = next`, `generation_++`, `updateMaxAlive()`.

Le cadre **sd computeRows** détaille le calcul d'une ligne : pour chaque cellule, `grid_.countNeighbors(r, c)`
(8 appels `isAlive`, chaque `Cell` interroge son `CellState`, appel virtuel), `grid_.isAlive(r, c)`,
`rule_->nextState(alive, n)` (appel virtuel, `ClassicRule` B3/S23), puis `next.setAlive(r, c, vivante)`
(sans effet sur un obstacle).

Dans la version console, `files_` existe toujours : `BoardConverter::toData` puis `IterationFiles::write`, qui appelle
`BoardFile::write` (`iteration_N.txt`). Enfin `updateState(before)` choisit l'état : `Extinct`, sinon `Stable`,
sinon `LimitReached`, sinon `Running`.

## 2. Démarrage avec un fichier : `game.exe boards/glider.txt --torus`

![Séquence 2](uml/sequence-2-start-with-file.png)

`CommandLine::parse` lit les arguments, `GameFactory::create` lit le fichier avec `BoardFile::read` (données) et construit
la grille avec `BoardConverter::toGrid`. Un fichier faux lève `std::runtime_error`, qui remonte jusqu'à `main`
(message, code de retour 1). Sinon `main` demande la vitesse et le maximum de générations, appelle
`GameFactory::outputFolder` (qui délègue à `IterationFiles::folderFor` en mode fichier) puis crée la `Simulation`, qui crée `glider_out/` et écrit `iteration_0.txt`.

## 3. Clic du joueur dans la fenêtre SFML

![Séquence 3](uml/sequence-3-gui-click.png)

`Renderer::pollEvents` transforme le clic en position de cellule (`r = y / cellSize_`, `c = x / cellSize_`) et appelle
`Grid::setAlive` (un clic gauche sur un obstacle ne fait rien : `handleClick` renvoie `false`). Quand la grille a changé, `main_gui` appelle `Simulation::gridChanged()` : une grille stable ou vide peut
évoluer à nouveau, mais `LimitReached` reste. Ensuite, si le jeu n'est pas en pause, que la simulation tourne et que le délai
est écoulé, `main_gui` appelle `Simulation::step()` (même déroulement que la séquence 1, sans fichiers), puis met à jour le titre
et dessine la grille.

# Diagrammes de classes

Ils correspondent aux en-têtes de `include/`. Notation UML : `+` public, `-` privé, souligné = statique,
italique = abstrait ; `«struct»`, `«enumeration»`, `«utility»` (seulement des méthodes statiques) sont des stéréotypes.
Le type est écrit après le nom (`nom : type`). Un attribut dessiné comme une association n'est pas répété dans la classe.

## 1. Couche métier (`metier`)

![Diagramme de classes - couche métier](uml/class-diagram-metier.png)

## 2. Couches présentation et données

![Diagramme de classes - présentation et données](uml/class-diagram-presentation-donnees.png)

**Explications.**
- Généralisation : `ClassicRule` hérite de la classe abstraite `Rule` ; `AliveState`, `DeadState` et `ObstacleState`
  héritent de la classe abstraite `CellState` ; `InputClosed` hérite de `std::runtime_error`.
- Composition (losange plein) : `Simulation` possède un `Game` (`game_`, 1) et 0..1 `IterationFiles` (`files_`,
  `unique_ptr`, absent en GUI) ; `Game` possède une `Grid` (`grid_`, 1) et une `Rule` (`rule_`, `unique_ptr`, 1) ;
  une `Grid` est faite de `rows × cols` objets `Cell` (`cells_`, 1..*).
- Association : chaque `Cell` pointe vers un `CellState` partagé (`state_`, multiplicité * vers 1). Ce n'est pas une
  composition : les états sont des objets uniques partagés, ils ne sont pas détruits avec la cellule.
- Dépendances (pointillés) : `GameFactory` crée le `Game` et utilise `GameSettings`, `Pattern`, `BoardConverter`,
  `BoardFile` (`read`) et `IterationFiles` (`folderFor`) ; `Simulation` utilise `BoardConverter::toData` pour écrire
  les itérations ; `Menu` et `SettingsScreen` utilisent `GameFactory` ; `ConsoleView` affiche une `Simulation` ;
  `Renderer` dessine et modifie une `Grid` et utilise `Pattern` (touches 1-5).
- Composition : `SettingsScreen` possède un `GuiSettings` (`s_`), qui contient un `GameSettings` (`game`),
  le délai (`delayMs = 100`) et la limite (`maxGenerations = 30`).

La vue d'ensemble des couches est dans [uml/architecture.png](uml/architecture.png).

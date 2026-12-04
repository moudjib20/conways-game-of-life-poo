# Conway's Game of Life (POO)

**Group 2** — Belouchrani Mustapha (Costifa), HOUAMEL Moudjib Abdelmouain (moudjib20)

**Teacher:** maryam-cesi was added to the repository.

## Presentation

An object-oriented C++17 implementation of Conway's Game of Life with two programs that share the same
business code: a console version (`game.exe`) and an SFML 3 graphical window (`game_gui.exe`).

## Features

- Conway's rule B3/S23 (a dead cell with 3 living neighbours is born; a living cell with 2 or 3 survives).
- Start from a random board, from ready-made patterns, or from a board file (`boards/glider.txt`).
- Fixed borders by default; optional torus (`--torus` or "Yes (torus)" in the window).
- Obstacles (`2` dead obstacle, `3` living obstacle) that never change.
- Statistics: generation number, alive cells and maximum alive cells.
- Stop conditions: empty board, stable board (still life), generation limit (10-5000).
- Console version: every generation is saved in `<name>_out/iteration_N.txt`.
- Window version: settings screen, mouse and keyboard editing, pause, speed.
- Parallel computation of a generation on big boards (threads).

### Rules

- Classic (B3/S23): a living cell with 2 or 3 living neighbours stays alive; a dead cell with exactly 3 living neighbours becomes alive.
- By default the borders are walls: a cell on the border simply has fewer neighbours (outside the board counts as dead).
- Bonus option: the board can wrap around (torus): left touches right, top touches bottom.
- Bonus: on big boards (2500 cells or more) `Game::step()` shares the rows between several threads (`std::thread`, at most 8). Each thread reads the current board and writes only its own rows of the next board, so no lock is needed.

## Architecture (three layers)

The code is split in three layers, one folder each in `include/` and `src/`.
Dependencies flow **presentation -> metier (business) -> donnees (data)**. The business layer
is therefore **not independent** of the data layer: `GameFactory` calls `BoardFile::read` and
`IterationFiles::folderFor`, `Simulation` owns an `IterationFiles` and `BoardConverter` converts to and from
`BoardData`. No file in `metier/` includes `presentation/`, and no file
in `donnees/` includes `metier/`.

| Layer | Class | Role |
|-------|-------|------|
| presentation | `CommandLine` | Reads `argv`: the board file and `--torus` (unknown option -> exception) |
| presentation | `Menu` | Asks the questions and checks the answers, fills `GameSettings`, asks `GameFactory` to build the game |
| presentation | `ConsoleView` | Prints the game in the terminal (the only class that prints the grid) |
| presentation | `SettingsScreen` | Settings window shown before the game (SFML): buttons, file path box, Play; asks `GameFactory` to build the game and shows its errors |
| presentation | `Renderer` | Draws the grid in an SFML window, mouse and keyboard |
| presentation | `main.cpp`, `main_gui.cpp` | Only connect the layers: build the game, call `Simulation::step()`, display |
| metier | `Rule`, `ClassicRule` | Abstract rule and Conway's rule (Strategy): another rule can be added later without changing `Game` |
| metier | `CellState`, `AliveState`, `DeadState`, `ObstacleState` | State of a cell (State pattern, one shared object per state) |
| metier | `Cell` | One cell of the board; points to its state |
| metier | `Grid` | The cells, neighbours (with or without wrap-around), obstacles, comparison |
| metier | `Game` | Owns a `Grid` and a `Rule`, computes one generation (`step()`), keeps `maxAlive()` |
| metier | `Simulation` | Runs a `Game` until it is empty, stable or at the generation limit; saves each generation in a folder (console version) |
| metier | `GameSettings`, `GameFactory` | The player's choices, and the factory that builds a ready-to-play `Game` (random, patterns or file) |
| metier | `BoardConverter` | `Grid` <-> `BoardData` |
| metier | `Pattern` | Ready-made shapes (glider, blinker, lwss, block, toad, beacon, pulsar) |
| donnees | `BoardFile`, `BoardData` | Reads / writes a board text file (numbers only, no `Grid`) |
| donnees | `IterationFiles` | The output folder (`glider_out/`, `random_out/`, `patterns_out/`) and the `iteration_N.txt` files |

The UML diagrams (architecture, class, sequence, and two activity diagrams: console and window) are in [docs/uml/](docs/uml/); their editable sources are in [docs/uml/src/](docs/uml/src/).
The technical report (in French) is [docs/rapport-technique.md](docs/rapport-technique.md); it also lists the differences between the console and the window version.

## OOP concepts

- **Encapsulation**: cell data is private and changed only through `setAlive`; a `Cell` hides its state pointer.
- **Inheritance**: `ClassicRule` inherits from `Rule`; `AliveState`, `DeadState` and `ObstacleState` inherit from `CellState`.
- **Polymorphism**: `Game` calls `rule_->nextState(...)` through a base pointer, and a `Cell` calls `state_->isAlive()` / `state_->symbol()`; the right class runs at runtime.
- **State pattern**: a `Cell` changes behaviour by pointing to another `CellState`. States have no data, so one object per state is shared by all cells and copying a `Grid` stays simple. The obstacles were added this way: a new subclass `ObstacleState`, without changing `Game` or the rules.
- **Abstract classes and virtual methods**: `Rule` and `CellState` cannot be instantiated.
- **Virtual copy**: `Rule::clone()` gives a new copy of a rule (used by the tests).
- **Composition**: `Game` owns a `Grid` and a `Rule` (`std::unique_ptr`); `Simulation` owns a `Game` and, in the console version, an `IterationFiles`.
- **Operator overloading**: `Grid::operator==`.
- **Static factory methods**: `Pattern::glider()` and similar, `GameFactory::create(settings)`.
- **Three layers**: the business layer does not depend on the console or SFML. It uses `BoardFile` to read boards and `IterationFiles` to write iteration files; only `BoardFile` / `IterationFiles` access the filesystem. Only `ConsoleView` prints, and only `SettingsScreen` / `Renderer` use SFML.
- **Exceptions**: wrong file (`std::runtime_error`), wrong argument or size (`std::invalid_argument`), input closed (`InputClosed`), all caught in `main`.

## Requirements

- g++ with C++17 support and `make` (on Windows: `mingw32-make`, for example MinGW-w64 13.1 or MSYS2 UCRT64).
- SFML **3** (only for the window version). SFML 2 does not work: the code uses the SFML 3 API.
- No library is needed for the console version and the tests.

## Installing SFML 3

- **Windows (MinGW-w64 13.1)**: download "SFML 3.0.2 - GCC 13.1.0 MinGW (SEH) 64-bit" from the SFML website and
  unzip it, for example in `C:\SFML-3.0.2`. The compiler must be the same version as the one SFML was built with.
  In PowerShell, before `mingw32-make gui`:
  ```
  $env:Path = "C:\mingw64-13.1\bin;C:\SFML-3.0.2\bin;" + $env:Path
  $env:CPLUS_INCLUDE_PATH = "C:\SFML-3.0.2\include"
  $env:LIBRARY_PATH = "C:\SFML-3.0.2\lib"
  ```
  `C:\SFML-3.0.2\bin` must stay in `Path` to start `game_gui.exe` (it contains the SFML DLLs).
- **Windows (MSYS2 UCRT64)**: `pacman -S mingw-w64-ucrt-x86_64-sfml`.
- **Linux**: SFML 3 from your distribution if it has version 3, otherwise built from source with CMake
  (`libsfml-dev` on Ubuntu 24.04 is SFML 2.6 and does not work). If SFML is installed in another folder, set
  `CPLUS_INCLUDE_PATH`, `LIBRARY_PATH` and `LD_LIBRARY_PATH` the same way.

## Build

### Console version

```
make            (Windows: mingw32-make)
```

Builds `game.exe`. No SFML needed.

### Window version

```
make gui        (Windows: mingw32-make gui)
```

Builds `game_gui.exe` with SFML 3 (`-lsfml-graphics -lsfml-window -lsfml-system`).

### All commands

| Command | What it does |
|---------|--------------|
| `make` | builds the console game `game.exe` |
| `make run` | builds and starts the console game |
| `make gui` | builds the graphical game `game_gui.exe` (SFML) |
| `make test` | builds and runs the unit tests `tests.exe` (no SFML needed) |
| `make clean` | removes the executables |

## Running

### Start with a board file (command line)

```
game.exe boards/glider.txt            (Windows: .\game.exe boards\glider.txt)
game.exe boards/glider.txt --torus    (same, with the edges connected)
make run ARGS="boards/glider.txt"
```

With a file, the program uses the Classic rule and skips the mode and size questions. It still asks for the speed and the maximum number of generations. If the file cannot be read, it prints the error and exits with code 1.
`game_gui.exe` accepts the same arguments: they fill the settings screen (File mode, the path, and Yes for wrap with `--torus`); the player still clicks Play.

### Output files (console version)

Every console run writes each iteration to files. With a board file (on the command line or with mode 3) the folder is named after the file: `boards/glider.txt` gives `glider_out/iteration_0.txt` (initial board), `iteration_1.txt`, `iteration_2.txt`, ... A random board is saved in `random_out/` and the patterns in `patterns_out/`. The files use the same format as the input file (`rows cols`, then cell values separated by spaces): normal boards use 0 and 1, while obstacle boards preserve 2 and 3. Old `iteration_*.txt` files in that folder are removed at the start. The folder is created in the current directory.

### Start without arguments (console menu)

In the console version, at start, choose 1 for a random board, 2 for the patterns or 3 to load a board from a file.
For modes 1 and 2 the program asks for the board size (5-50 rows, 5-80 columns), then `y` or `n` to "Wrap around the edges?".
In mode 3 the size comes from the file; the program asks for the path again while the file is wrong, then asks the wrap question.
Then the program asks for the delay between generations (speed: 300, 100 or 30 ms) and the maximum number of generations (10-5000, no default value).
The console shows the board with `1` (alive) and `0` (dead), the same values as the board files (`3` / `2` for obstacles).
The console header and the window title show the current generation, the alive count and the maximum alive count (`Max alive`).
The console program stops when the board is empty, stops changing, or reaches the generation limit.
The window stops computing when the board is empty (`[EMPTY]` in the title), stops changing (`[STABLE]`) or reaches the limit (`[LIMIT REACHED]`), but stays open; if the player changes an empty or stable board, it starts again (the limit stays).

### Settings screen (window version)

`game_gui.exe` asks nothing in the terminal. It first opens a settings window (the rule is Conway B3/S23): start mode
(Random / Patterns / File), board file path (click on the box and type), rows and columns (`-` / `+` buttons, 5-50 and 5-80,
not used in File mode), wrap around (No / Yes), speed (300 / 100 / 30 ms) and maximum generations (**30 by default**, 10-5000,
buttons -100 / -10 / +10 / +100). The maximum number of generations is not the speed: "Fast 30 ms" is the delay between two generations.
Click **PLAY** or press Enter. If the file cannot be read, the error is shown in red on the same screen and the player can fix the path.
Closing this window quits the program.

### Window controls

In the SFML window (`.\game_gui.exe` after `make gui`):

| Key | What it does |
|-----|--------------|
| Click | toggles a cell (alive or dead) |
| Right click | turns a cell into an obstacle, or back into a normal cell (keeps alive / dead) |
| 1 to 5 | places a pattern under the mouse: 1 glider, 2 blinker, 3 block, 4 LWSS, 5 pulsar |
| Space | pause or resume |
| R | fills the board randomly |
| C | clears the board |
| Up / Down | changes the speed |

Run the console version with `make run`. The window version needs two steps: `make gui` builds it, then `.\game_gui.exe` starts it.

## Tests

```
make test       (Windows: mingw32-make test)
```

The 48 test functions print `All tests passed.` when everything is correct. They cover the grid (with and without
wrap-around), the rules, reading and writing board files (missing file, empty file, wrong dimensions, missing or
extra lines, wrong values, impossible write), the patterns, the maximum alive count, the obstacles, the stop
conditions of `Simulation` (empty, stable, limit, wrong limit), the iteration files, `GameFactory`, `CommandLine`
and the parallel step on a big board (compared with the one-thread result).
`runAndCompare(initial, expected, iterations, rule)` runs the real `Game` and compares the result with the expected grid.

## File format

```
5 10
0 0 1 0 0 0 0 0 0 0
0 0 0 1 0 0 0 0 0 0
0 1 1 1 0 0 0 0 0 0
0 0 0 0 0 0 0 0 0 0
0 0 0 0 0 0 0 0 0 0
```

The first line is `rows cols`. Then there are `rows` lines with `cols` values separated by spaces. Normal boards use `0` for dead cells and `1` for living cells. Empty lines are ignored. Examples are in `boards/`.

Obstacle boards additionally use `2` for a dead obstacle and `3` for a living obstacle. Obstacles never change (see `boards/test_obstacles.txt`).

`BoardFile::read` stops with a clear error (`std::runtime_error`) when:

- the file cannot be opened,
- the first line is not two numbers, or the size is wrong (rows 1-100, columns 1-200),
- there are fewer lines than `rows` (missing lines) or more,
- a line does not have exactly `cols` values,
- a value is not `0`, `1`, `2` or `3`.

## Folder organisation

```
include/presentation/   CommandLine.h, Menu.h, ConsoleView.h, Renderer.h, SettingsScreen.h
include/metier/         CellState.h, Cell.h, Grid.h, Rule.h, Game.h, Pattern.h,
                        GameSettings.h, GameFactory.h, BoardConverter.h, Simulation.h
include/donnees/        BoardFile.h, IterationFiles.h
src/presentation/       CommandLine.cpp, Menu.cpp, ConsoleView.cpp, Renderer.cpp, SettingsScreen.cpp,
                        main.cpp (console) and main_gui.cpp (window)
src/metier/             matching .cpp files of include/metier/
src/donnees/            BoardFile.cpp, IterationFiles.cpp
tests/                  tests.cpp
boards/                 example board files (glider, blinker, obstacles, wrong files used by the tests)
assets/fonts/           DejaVuSans.ttf, the font of the settings screen (free license in the same folder)
docs/                   technical report (French), class / sequence / activity explanations
docs/uml/               UML diagrams (PNG)
docs/uml/src/           editable sources of the diagrams and build.sh to regenerate the PNG
docs/captures/          real screenshots of the console, the window and the tests
Makefile                build commands
```

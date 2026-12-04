#include "donnees/BoardFile.h"
#include "donnees/IterationFiles.h"
#include "metier/BoardConverter.h"
#include "metier/Cell.h"
#include "metier/CellState.h"
#include "metier/Game.h"
#include "metier/GameFactory.h"
#include "metier/Grid.h"
#include "metier/Pattern.h"
#include "metier/Rule.h"
#include "metier/Simulation.h"
#include "presentation/CommandLine.h"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

static int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cout << "FAIL line " << __LINE__ << ": " #cond << "\n"; \
            failures++;                                                  \
        }                                                                \
    } while (0)

// ---------- helpers ----------

// Builds a grid from text: '#' = alive, '.' = dead, '@' = alive obstacle, 'x' = dead obstacle.
// All lines must have the same length.
Grid gridFromText(const std::vector<std::string>& lines, bool wrap = false) {
    Grid g(static_cast<int>(lines.size()), static_cast<int>(lines[0].size()), wrap);
    for (size_t r = 0; r < lines.size(); r++)
        for (size_t c = 0; c < lines[r].size(); c++) {
            int row = static_cast<int>(r), col = static_cast<int>(c);
            if (lines[r][c] == '#') g.setAlive(row, col, true);
            if (lines[r][c] == '@') g.setObstacle(row, col, true);   // alive obstacle
            if (lines[r][c] == 'x') g.setObstacle(row, col, false);  // dead obstacle
        }
    return g;
}

// Runs the real Game for "iterations" generations, starting from "initial" with "rule",
// and returns true if the result is exactly "expected".
bool runAndCompare(const Grid& initial, const Grid& expected, int iterations, const Rule& rule) {
    Game game(initial.rows(), initial.cols(), rule.clone());
    game.grid() = initial;  // copies the cells and the wrap option
    for (int i = 0; i < iterations; i++) game.step();
    return game.grid() == expected;
}

// ---------- tests ----------

void testCellStates() {
    Cell cell;  // a new cell is dead
    CHECK(!cell.isAlive());
    CHECK(cell.symbol() == '0');
    cell.setAlive(true);
    CHECK(cell.isAlive());
    CHECK(cell.symbol() == '1');
    CHECK(&cell.state() == &AliveState::instance());  // shared state object

    // Polymorphism: the same call through a CellState reference gives different answers.
    const CellState& alive = AliveState::instance();
    const CellState& dead = DeadState::instance();
    CHECK(alive.isAlive());
    CHECK(!dead.isAlive());

    Cell copy = cell;  // copying a cell copies its state
    CHECK(copy == cell);
    copy.setAlive(false);
    CHECK(!copy.isAlive());
    CHECK(!(copy == cell));
}

void testGridBasics() {
    Grid g(5, 5);
    CHECK(g.aliveCount() == 0);
    g.setAlive(2, 2, true);
    CHECK(g.isAlive(2, 2));
    CHECK(g.aliveCount() == 1);
    g.setAlive(2, 2, false);
    CHECK(!g.isAlive(2, 2));
}

void testWrapAround() {
    Grid g(5, 5, true);  // wrap-around option
    g.setAlive(-1, -1, true);
    CHECK(g.isAlive(4, 4));
    CHECK(g.isAlive(-1, -1));
    CHECK(g.countNeighbors(0, 0) == 1);
}

void testNeighbors() {
    Grid g(7, 7);
    g.setAlive(3, 2, true);
    g.setAlive(3, 3, true);
    g.setAlive(3, 4, true);
    CHECK(g.countNeighbors(2, 3) == 3);
    CHECK(g.countNeighbors(3, 3) == 2);
}

void testEquality() {
    Grid a(5, 5), b(5, 5);
    CHECK(a == b);
    a.setAlive(1, 1, true);
    CHECK(!(a == b));
    b.setAlive(1, 1, true);
    CHECK(a == b);
}

void testBlinker() {
    Game game(7, 7);
    Pattern::blinker().placeOn(game.grid(), 3, 2);
    game.step();
    CHECK(game.grid().isAlive(2, 3));
    CHECK(game.grid().isAlive(3, 3));
    CHECK(game.grid().isAlive(4, 3));
    CHECK(game.grid().aliveCount() == 3);
    game.step();
    CHECK(game.grid().isAlive(3, 2));
    CHECK(game.grid().isAlive(3, 3));
    CHECK(game.grid().isAlive(3, 4));
    CHECK(game.generation() == 2);
}

void testBlockIsStable() {
    Game game(6, 6);
    Pattern::block().placeOn(game.grid(), 2, 2);
    Grid before = game.grid();
    game.step();
    CHECK(game.grid() == before);
}

void testGliderMoves() {
    Game game(10, 10);
    Pattern::glider().placeOn(game.grid(), 1, 1);
    for (int i = 0; i < 4; i++) game.step();

    Grid expected(10, 10);
    Pattern::glider().placeOn(expected, 2, 2);
    CHECK(game.grid() == expected);
}

void testLonelyCellDies() {
    Game game(5, 5);
    game.grid().setAlive(2, 2, true);
    game.step();
    CHECK(game.grid().aliveCount() == 0);
}

void testRules() {
    ClassicRule classic;
    CHECK(classic.nextState(true, 2));
    CHECK(classic.nextState(true, 3));
    CHECK(!classic.nextState(true, 4));
    CHECK(classic.nextState(false, 3));
    CHECK(!classic.nextState(false, 6));
    CHECK(!classic.nextState(false, 2));

    const Rule& r = classic;  // polymorphism: base reference
    CHECK(r.nextState(false, 3));
    CHECK(r.name() == "Classic (B3/S23)");
}

void testGameUsesRule() {
    Game game(5, 5, std::make_unique<ClassicRule>());
    CHECK(game.rule().name() == "Classic (B3/S23)");
}

void testBoardFile() {
    BoardData data = BoardFile::read("boards/test_blinker.txt");
    CHECK(data.rows == 5);
    CHECK(data.cols == 5);

    Grid g = BoardConverter::toGrid(data, false);
    CHECK(g.aliveCount() == 3);
    CHECK(g.isAlive(1, 2));
    CHECK(g.isAlive(2, 2));
    CHECK(g.isAlive(3, 2));
}

void testBoardFileMissing() {
    bool thrown = false;
    try {
        BoardFile::read("boards/does_not_exist.txt");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testBoardFileBadValue() {
    bool thrown = false;
    try {
        BoardFile::read("boards/test_bad_value.txt");  // contains a 5
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testBoardFileBadSize() {
    bool thrown = false;
    try {
        BoardFile::read("boards/test_bad_size.txt");  // "0 5" on the first line
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testBoardFileWriteAndRead() {
    Grid g(4, 6);
    g.setAlive(0, 0, true);
    g.setAlive(1, 3, true);
    g.setAlive(3, 5, true);
    BoardFile::write(BoardConverter::toData(g), "test_write_tmp.txt");

    BoardData data = BoardFile::read("test_write_tmp.txt");
    CHECK(data.rows == 4);
    CHECK(data.cols == 6);
    Grid back = BoardConverter::toGrid(data, false);
    CHECK(back == g);
    std::remove("test_write_tmp.txt");
}

void testNoWrapBorders() {
    Grid g(5, 5);  // default: no wrap-around
    CHECK(!g.wraps());
    g.setAlive(4, 4, true);
    CHECK(g.countNeighbors(0, 0) == 0);  // the opposite corner is not a neighbour
    CHECK(g.countNeighbors(3, 3) == 1);
    CHECK(!g.isAlive(-1, -1));           // outside the board = dead
    g.setAlive(-1, 2, true);             // ignored
    CHECK(g.aliveCount() == 1);
}

void testGliderCornerWrapAndNoWrap() {
    // A glider near the bottom-right corner of a 6x6 board, moved for 4 generations.
    Game withWrap(6, 6);
    withWrap.grid().setWrap(true);
    Pattern::glider().placeOn(withWrap.grid(), 3, 3);
    Game noWrap(6, 6);
    Pattern::glider().placeOn(noWrap.grid(), 3, 3);
    for (int i = 0; i < 4; i++) {
        withWrap.step();
        noWrap.step();
    }

    // With wrap the glider crosses the corner and keeps its 5 cells, one row and one column further.
    Grid expected(6, 6, true);
    Pattern::glider().placeOn(expected, 4, 4);
    CHECK(withWrap.grid() == expected);
    CHECK(withWrap.grid().aliveCount() == 5);

    // Without wrap it hits the corner and becomes something else.
    CHECK(!(noWrap.grid() == withWrap.grid()));
}

void testBoardFileBadRow() {
    bool thrown = false;
    try {
        BoardFile::read("boards/test_bad_row.txt");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testBoardFileTooFewRows() {
    bool thrown = false;
    try {
        BoardFile::read("boards/test_few_rows.txt");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testToadPeriod2() {
    Game game(10, 10);
    Pattern::toad().placeOn(game.grid(), 3, 3);
    Grid start = game.grid();
    game.step();
    CHECK(!(game.grid() == start));
    game.step();
    CHECK(game.grid() == start);
}

void testBeaconPeriod2() {
    Game game(10, 10);
    Pattern::beacon().placeOn(game.grid(), 3, 3);
    Grid start = game.grid();
    game.step();
    CHECK(!(game.grid() == start));
    game.step();
    CHECK(game.grid() == start);
}

void testPulsarPeriod3() {
    Game game(20, 20);
    Pattern::pulsar().placeOn(game.grid(), 3, 3);
    Grid start = game.grid();
    game.step();
    CHECK(!(game.grid() == start));
    game.step();
    game.step();
    CHECK(game.grid() == start);
}

void testMaxAlive() {
    Game game(10, 10);
    Pattern::blinker().placeOn(game.grid(), 3, 3);
    game.step();
    game.step();
    CHECK(game.maxAlive() == 3);
}

void testClear() {
    Grid g(5, 5);
    g.randomize(1.0);
    CHECK(g.aliveCount() == 25);
    g.clear();
    CHECK(g.aliveCount() == 0);
}

void testMaxAliveAtStart() {
    Game game(10, 10);
    Pattern::blinker().placeOn(game.grid(), 3, 3);
    CHECK(game.maxAlive() == 3);
}

// The expected grids below were checked by hand: for each cell we counted its living
// neighbours in the previous grid and applied B3/S23 (born with 3, survives with 2 or 3).

void testCompareBlinker() {
    ClassicRule classic;
    Grid start = gridFromText({".....",
                               ".....",
                               ".###.",
                               ".....",
                               "....."});
    // Middle cell: 2 neighbours, survives. Ends: 1 neighbour, die.
    // Cells above and below the middle: 3 neighbours, born.
    Grid after1 = gridFromText({".....",
                                "..#..",
                                "..#..",
                                "..#..",
                                "....."});
    CHECK(runAndCompare(start, after1, 1, classic));
    CHECK(runAndCompare(start, start, 2, classic));  // period 2: back to the start
}

void testCompareBlockStable() {
    ClassicRule classic;
    // Every block cell has 3 neighbours (survives), no dead cell has exactly 3 (no birth).
    Grid block = gridFromText({"....",
                               ".##.",
                               ".##.",
                               "...."});
    CHECK(runAndCompare(block, block, 1, classic));
    CHECK(runAndCompare(block, block, 5, classic));
}

void testCompareGlider() {
    ClassicRule classic;
    Grid start = gridFromText({"........",
                               "..#.....",
                               "...#....",
                               ".###....",
                               "........",
                               "........",
                               "........",
                               "........"});
    // After 4 generations the glider has the same shape, one row down and one column right.
    Grid after4 = gridFromText({"........",
                                "........",
                                "...#....",
                                "....#...",
                                "..###...",
                                "........",
                                "........",
                                "........"});
    CHECK(runAndCompare(start, after4, 4, classic));
}

void testCompareEmptyStaysEmpty() {
    ClassicRule classic;
    Grid empty(6, 6);  // no living cell: no cell can have 3 neighbours
    CHECK(runAndCompare(empty, empty, 3, classic));
}

void testCompareOneByOne() {
    ClassicRule classic;
    Grid alive = gridFromText({"#"});
    Grid dead = gridFromText({"."});
    // A 1x1 board has no neighbour (outside the board is dead): the cell dies...
    CHECK(runAndCompare(alive, dead, 1, classic));
    // ...and a dead cell stays dead.
    CHECK(runAndCompare(dead, dead, 1, classic));
}

void testCompareBordersNoWrap() {
    ClassicRule classic;
    // Blinker on the top border: the cell above the middle would be outside the board.
    Grid top = gridFromText({".###.",
                             ".....",
                             "....."});
    // (0,2) has 2 neighbours: survives. (0,1) and (0,3) have 1: die. (1,2) has 3: born.
    Grid top1 = gridFromText({"..#..",
                              "..#..",
                              "....."});
    // Each of the 2 cells has 1 neighbour: both die. No dead cell has 3: empty board.
    Grid top2(3, 5);
    CHECK(runAndCompare(top, top1, 1, classic));
    CHECK(runAndCompare(top, top2, 2, classic));

    // A block in a corner is still stable: outside cells are dead, so nothing is born there.
    Grid corner = gridFromText({"##..",
                                "##..",
                                "....",
                                "...."});
    CHECK(runAndCompare(corner, corner, 3, classic));

    // A glider moving into the bottom-right corner turns into a block after 4 generations.
    Grid glider = gridFromText({"......",
                                "......",
                                "......",
                                "....#.",
                                ".....#",
                                "...###"});
    Grid block = gridFromText({"......",
                               "......",
                               "......",
                               "......",
                               "....##",
                               "....##"});
    CHECK(runAndCompare(glider, block, 4, classic));
}

// ---- Obstacles (bonus) ----

void testObstacleCell() {
    Cell cell;
    cell.setObstacle(true);
    CHECK(cell.isObstacle());
    CHECK(cell.isAlive());
    CHECK(cell.symbol() == '3');
    cell.setAlive(false);  // an obstacle never changes
    CHECK(cell.isAlive());
    cell.removeObstacle();  // back to a normal alive cell
    CHECK(!cell.isObstacle());
    CHECK(cell.isAlive());
    cell.setAlive(false);
    CHECK(!cell.isAlive());

    // Polymorphism: an obstacle is used through a CellState reference like the other states.
    const CellState& deadObstacle = ObstacleState::dead();
    CHECK(!deadObstacle.isAlive());
    CHECK(deadObstacle.isObstacle());
    CHECK(deadObstacle.symbol() == '2');
    CHECK(!AliveState::instance().isObstacle());
}

void testCompareObstacles() {
    ClassicRule classic;
    // A dead obstacle above the middle of a blinker: the cell (1,2) has 3 living
    // neighbours but it cannot be born. The cell (3,2) is born as usual.
    Grid start = gridFromText({".....",
                               "..x..",
                               ".###.",
                               ".....",
                               "....."});
    Grid next = gridFromText({".....",
                              "..x..",
                              "..#..",
                              "..#..",
                              "....."});
    CHECK(runAndCompare(start, next, 1, classic));

    // An alive obstacle in the middle of a blinker. It never dies and it counts as a
    // living neighbour, so the blinker still turns: period 2.
    Grid h = gridFromText({".....",
                           ".#@#.",
                           "....."});
    Grid v = gridFromText({"..#..",
                           "..@..",
                           "..#.."});
    CHECK(runAndCompare(h, v, 1, classic));
    CHECK(runAndCompare(h, h, 2, classic));

    // A lonely alive obstacle stays alive (a normal lonely cell would die).
    Grid lonely = gridFromText({"...",
                                ".@.",
                                "..."});
    CHECK(runAndCompare(lonely, lonely, 5, classic));
}

void testObstacleFile() {
    // boards/test_obstacles.txt: 3 = alive obstacle, 2 = dead obstacle
    BoardData data = BoardFile::read("boards/test_obstacles.txt");
    Grid g = BoardConverter::toGrid(data, false);
    CHECK(g.isObstacle(1, 2) && g.isAlive(1, 2));
    CHECK(g.isObstacle(2, 0) && !g.isAlive(2, 0));
    CHECK(!g.isObstacle(1, 1) && g.isAlive(1, 1));

    // Writing and reading again keeps the obstacles.
    BoardFile::write(BoardConverter::toData(g), "tests_obstacles_tmp.txt");
    BoardData again = BoardFile::read("tests_obstacles_tmp.txt");
    std::remove("tests_obstacles_tmp.txt");
    CHECK(again.cells == data.cells);

    // clear() removes the obstacles too.
    g.clear();
    CHECK(!g.isObstacle(1, 2));
    CHECK(g.aliveCount() == 0);
}

// ---------- tests added with the three-layer version ----------

void testGridWrongSize() {
    bool thrown = false;
    try {
        Grid g(0, 5);  // would make toInside() divide by zero with wrap
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);

    Grid g(3, 3);
    thrown = false;
    try {
        g.cell(3, 0);  // outside the board
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testGameNullRule() {
    bool thrown = false;
    try {
        Game game(5, 5, nullptr);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testGameFactory() {
    GameSettings settings;
    settings.mode = StartMode::Patterns;
    settings.rows = 20;
    settings.cols = 40;
    settings.wrap = true;
    Game game = GameFactory::create(settings);
    CHECK(game.grid().rows() == 20 && game.grid().cols() == 40);
    CHECK(game.grid().wraps());
    CHECK(game.grid().aliveCount() > 0);
    CHECK(game.rule().name() == "Classic (B3/S23)");

    GameSettings file;
    file.mode = StartMode::File;
    file.filePath = "boards/test_blinker.txt";
    Game fromFile = GameFactory::create(file);
    CHECK(fromFile.grid().rows() == 5 && fromFile.grid().aliveCount() == 3);
    CHECK(!fromFile.grid().wraps());
    CHECK(GameFactory::outputFolder(file) == "test_blinker_out");
    CHECK(GameFactory::outputFolder(settings) == "patterns_out");

    file.filePath = "boards/does_not_exist.txt";
    bool thrown = false;
    try {
        GameFactory::create(file);
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testSimulationStable() {
    // A block never changes: the simulation stops after one generation.
    Simulation sim(Game(gridFromText({"....",
                                      ".##.",
                                      ".##.",
                                      "...."}), std::make_unique<ClassicRule>()), 100);
    CHECK(sim.isRunning());
    CHECK(sim.step());
    CHECK(sim.state() == SimulationState::Stable);
    CHECK(!sim.step());  // nothing more is computed
    CHECK(sim.game().generation() == 1);
}

void testSimulationExtinct() {
    Simulation sim(Game(gridFromText({"...",
                                      ".#.",
                                      "..."}), std::make_unique<ClassicRule>()), 100);
    sim.step();
    CHECK(sim.state() == SimulationState::Extinct);

    Simulation empty(Game(3, 3), 100);  // empty from the start
    CHECK(empty.state() == SimulationState::Extinct);
}

void testSimulationLimit() {
    // A blinker never stops (period 2): the limit stops it.
    Simulation sim(Game(gridFromText({".....",
                                      "..#..",
                                      "..#..",
                                      "..#..",
                                      "....."}), std::make_unique<ClassicRule>()), 7);
    while (sim.isRunning()) sim.step();
    CHECK(sim.state() == SimulationState::LimitReached);
    CHECK(sim.game().generation() == 7);
}

void testSimulationGridChanged() {
    Simulation sim(Game(gridFromText({"....",
                                      ".##.",
                                      ".##.",
                                      "...."}), std::make_unique<ClassicRule>()), 100);
    sim.step();
    CHECK(sim.state() == SimulationState::Stable);
    sim.game().grid().setAlive(0, 0, true);  // the player clicks a cell
    sim.gridChanged();
    CHECK(sim.isRunning());
}

void testSimulationWritesIterations() {
    std::string folder = "test_iterations_tmp_out";
    {
        Simulation sim(Game(gridFromText({".....",
                                          "..#..",
                                          "..#..",
                                          "..#..",
                                          "....."}), std::make_unique<ClassicRule>()), 3, folder);
        while (sim.isRunning()) sim.step();
        CHECK(sim.outputFolder() == folder);
    }
    for (int i = 0; i <= 3; i++)
        CHECK(std::filesystem::exists(folder + "/iteration_" + std::to_string(i) + ".txt"));
    BoardData first = BoardFile::read(folder + "/iteration_1.txt");
    CHECK(first.cells[2][1] == 1 && first.cells[2][2] == 1 && first.cells[2][3] == 1);
    std::filesystem::remove_all(folder);
    CHECK(IterationFiles::folderFor("boards/glider.txt") == "glider_out");
}

void testCommandLine() {
    const char* none[] = {"game.exe"};
    CommandLineOptions a = CommandLine::parse(1, none);
    CHECK(a.filePath.empty() && !a.torus);

    const char* file[] = {"game.exe", "boards/glider.txt", "--torus"};
    CommandLineOptions b = CommandLine::parse(3, file);
    CHECK(b.filePath == "boards/glider.txt" && b.torus);

    const char* bad[] = {"game.exe", "--wrap"};
    bool thrown = false;
    try {
        CommandLine::parse(2, bad);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);

    const char* two[] = {"game.exe", "a.txt", "b.txt"};
    thrown = false;
    try {
        CommandLine::parse(3, two);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

// Big board (60 x 80 = 4800 cells): Game::step shares the rows between threads.
// Ten gliders spread over all the rows must give exactly the same result as on
// small boards: after 4 generations each glider is 1 row lower and 1 column to the right.
void testParallelStep() {
    Grid start(60, 80), expected(60, 80);
    for (int i = 0; i < 10; i++) {
        int top = i * 5 + 2, left = (i * 7) % 70 + 2;
        Pattern::glider().placeOn(start, top, left);
        Pattern::glider().placeOn(expected, top + 1, left + 1);
    }
    ClassicRule classic;
    CHECK(runAndCompare(start, expected, 4, classic));
}

// Writes a small text file for the file tests below.
static void writeText(const std::string& path, const std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "w");
    std::fputs(text.c_str(), f);
    std::fclose(f);
}

// Returns true if BoardFile::read(path) throws std::runtime_error.
static bool readFails(const std::string& path) {
    try {
        BoardFile::read(path);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// File errors not covered above: empty file, wrong first line, more lines than announced.
void testBoardFileOtherErrors() {
    writeText("test_empty_tmp.txt", "");
    CHECK(readFails("test_empty_tmp.txt"));
    writeText("test_header_tmp.txt", "2 x\n0 0\n0 0\n");
    CHECK(readFails("test_header_tmp.txt"));
    writeText("test_header_tmp.txt", "2 2 7\n0 0\n0 0\n");  // three numbers on the first line
    CHECK(readFails("test_header_tmp.txt"));
    writeText("test_extra_tmp.txt", "2 2\n0 1\n1 0\n1 1\n");  // 3 rows for "2 2"
    CHECK(readFails("test_extra_tmp.txt"));
    writeText("test_blank_tmp.txt", "\n2 2\n\n0 1\n\n1 0\n\n");  // empty lines are ignored
    CHECK(!readFails("test_blank_tmp.txt"));
    std::remove("test_empty_tmp.txt");
    std::remove("test_header_tmp.txt");
    std::remove("test_extra_tmp.txt");
    std::remove("test_blank_tmp.txt");
}

// Writing is impossible: missing folder for BoardFile, a file in place of the
// output folder for IterationFiles (and so for Simulation).
void testWriteImpossible() {
    bool thrown = false;
    try {
        BoardFile::write(BoardConverter::toData(Grid(2, 2)), "no_such_folder_tmp/out.txt");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);

    writeText("blocking_file_tmp", "not a folder");
    thrown = false;
    try {
        IterationFiles files("blocking_file_tmp/out");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);

    thrown = false;
    try {
        Simulation sim(Game(gridFromText({"#"}), std::make_unique<ClassicRule>()), 10,
                       "blocking_file_tmp/out");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    std::remove("blocking_file_tmp");
}

// The generation limit must be at least 1.
void testSimulationBadLimit() {
    bool thrown = false;
    try {
        Simulation sim(Game(3, 3), 0);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

int main() {
    testCellStates();
    testGridBasics();
    testWrapAround();
    testNeighbors();
    testEquality();
    testBlinker();
    testBlockIsStable();
    testGliderMoves();
    testLonelyCellDies();
    testRules();
    testGameUsesRule();
    testBoardFile();
    testBoardFileMissing();
    testBoardFileBadRow();
    testBoardFileTooFewRows();
    testBoardFileBadValue();
    testBoardFileBadSize();
    testBoardFileWriteAndRead();
    testNoWrapBorders();
    testGliderCornerWrapAndNoWrap();
    testToadPeriod2();
    testBeaconPeriod2();
    testPulsarPeriod3();
    testMaxAlive();
    testClear();
    testMaxAliveAtStart();
    testCompareBlinker();
    testCompareBlockStable();
    testCompareGlider();
    testCompareEmptyStaysEmpty();
    testCompareOneByOne();
    testCompareBordersNoWrap();
    testObstacleCell();
    testCompareObstacles();
    testObstacleFile();
    testGridWrongSize();
    testGameNullRule();
    testGameFactory();
    testSimulationStable();
    testSimulationExtinct();
    testSimulationLimit();
    testSimulationGridChanged();
    testSimulationWritesIterations();
    testCommandLine();
    testParallelStep();
    testBoardFileOtherErrors();
    testWriteImpossible();
    testSimulationBadLimit();

    if (failures == 0)
        std::cout << "All tests passed.\n";
    else
        std::cout << failures << " check(s) failed.\n";
    return failures == 0 ? 0 : 1;
}
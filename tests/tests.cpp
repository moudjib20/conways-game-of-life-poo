#include "CellState.h"
#include "ConsoleRenderer.h"
#include "Game.h"
#include "Grid.h"
#include "GridIO.h"
#include "Pattern.h"
#include "Rule.h"
#include "Simulation.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#ifndef TEST_DATA_DIR
#define TEST_DATA_DIR "tests/data"
#endif

namespace fs = std::filesystem;

static std::string dataFile(const std::string& name) {
    return std::string(TEST_DATA_DIR) + "/" + name;
}

static int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cout << "FAIL line " << __LINE__ << ": " #cond << "\n"; \
            failures++;                                                  \
        }                                                                \
    } while (0)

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
    Grid g(5, 5);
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

// ---- Tests ajoutés : règles, fichiers, obstacles, bords, itération t ----

void testRuleTable() {
    ConwayRule rule;
    // Cellule vivante : survit avec 2 ou 3 voisines seulement.
    for (int n = 0; n <= 8; n++)
        CHECK(rule.nextAlive(true, n) == (n == 2 || n == 3));
    // Cellule morte : naît avec exactement 3 voisines.
    for (int n = 0; n <= 8; n++)
        CHECK(rule.nextAlive(false, n) == (n == 3));

    HighLifeRule highLife;
    CHECK(highLife.nextAlive(false, 6));
    CHECK(!rule.nextAlive(false, 6));
}

void testCellStatesPolymorphism() {
    ConwayRule rule;
    const CellState& alive = AliveState::instance();
    const CellState& dead = DeadState::instance();
    CHECK(&alive.next(rule, 3) == &AliveState::instance());
    CHECK(&alive.next(rule, 1) == &DeadState::instance());
    CHECK(&dead.next(rule, 3) == &AliveState::instance());
    // Les obstacles redéfinissent next() : ils ne changent jamais.
    CHECK(&ObstacleState::dead().next(rule, 3) == &ObstacleState::dead());
    CHECK(&ObstacleState::alive().next(rule, 0) == &ObstacleState::alive());
    CHECK(ObstacleState::alive().isAlive() && ObstacleState::alive().isObstacle());
    CHECK(&CellState::of(true, false) == &AliveState::instance());
    CHECK(&CellState::of(false, true) == &ObstacleState::dead());
}

void testHighLifeRuleInGame() {
    // Avec HighLife, une cellule morte entourée de 6 vivantes naît.
    Grid g(7, 7);
    g.setAlive(2, 2, true); g.setAlive(2, 3, true); g.setAlive(2, 4, true);
    g.setAlive(4, 2, true); g.setAlive(4, 3, true); g.setAlive(4, 4, true);
    Game conway(g);
    Game highLife(g, std::make_unique<HighLifeRule>());
    conway.step();
    highLife.step();
    CHECK(!conway.grid().isAlive(3, 3));
    CHECK(highLife.grid().isAlive(3, 3));
}

void testParallelMatchesSequential() {
    // Le calcul en parallèle doit donner exactement le même résultat.
    Grid start(120, 90);
    start.randomize(0.35);
    start.setObstacle(10, 10, true);
    Game sequential(start);
    Game parallel(start);
    sequential.setThreadCount(1);
    parallel.setThreadCount(4);
    for (int i = 0; i < 30; i++) {
        sequential.step();
        parallel.step();
    }
    CHECK(sequential.grid() == parallel.grid());
}

void testParseAndToString() {
    Grid g = GridIO::parse("3 4\n0 1 0 0\n2 0 3 0\n0 0 0 1\n");
    CHECK(g.rows() == 3);
    CHECK(g.cols() == 4);
    CHECK(g.isAlive(0, 1));
    CHECK(g.isObstacle(1, 0) && !g.isAlive(1, 0));
    CHECK(g.isObstacle(1, 2) && g.isAlive(1, 2));
    CHECK(g.aliveCount() == 3);
    // Aller-retour : écrire puis relire donne la même grille.
    CHECK(GridIO::parse(GridIO::toString(g)) == g);
    // Le format compact sans espaces est aussi accepté.
    CHECK(GridIO::parse("2 3\n010\n111\n").aliveCount() == 4);
}

void testInvalidFiles() {
    bool thrown = false;
    try { GridIO::parse("2 2\n0 1\n"); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);  // cellules manquantes
    thrown = false;
    try { GridIO::parse("2 2\n0 1\n5 0\n"); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);  // valeur inconnue
    thrown = false;
    try { GridIO::load(dataFile("fichier_inexistant.txt")); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
}

void testOutputDirectoryName() {
    CHECK(fs::path(GridIO::outputDirectoryFor("glider.txt")) == fs::path("glider_out"));
    CHECK(fs::path(GridIO::outputDirectoryFor("exemples/glider.txt")) == fs::path("exemples/glider_out"));
}

void testCheckIterationFromFiles() {
    // Fonction demandée : vérifier la grille obtenue à l'itération t.
    Grid glider = GridIO::load(dataFile("glider_t0.txt"));
    CHECK(Simulation::checkIteration(glider, 4, GridIO::load(dataFile("glider_t4.txt"))));
    CHECK(!Simulation::checkIteration(glider, 3, GridIO::load(dataFile("glider_t4.txt"))));

    Grid blinker = GridIO::load(dataFile("blinker_t0.txt"));
    CHECK(Simulation::checkIteration(blinker, 1, GridIO::load(dataFile("blinker_t1.txt"))));
    CHECK(Simulation::checkIteration(blinker, 2, blinker));      // période 2
    CHECK(Simulation::checkIteration(blinker, 100, blinker));
}

void testGliderCrossesTorus() {
    // Sur une grille torique 10x10, le glider revient à sa place après 40 itérations.
    Grid start(10, 10);
    Pattern::glider().placeOn(start, 1, 1);
    CHECK(Simulation::checkIteration(start, 40, start));
}

void testNonToricBorders() {
    Grid g(5, 5, false);
    g.setAlive(0, 0, true);
    CHECK(!g.isAlive(-1, -1));          // hors grille = morte
    CHECK(g.countNeighbors(4, 4) == 0); // pas de voisin par le bord
    g.setToric(true);
    CHECK(g.countNeighbors(4, 4) == 1);

    // Un blinker collé au bord ne survit pas de la même façon sans tore.
    Grid edge(5, 5, false);
    Pattern::blinker().placeOn(edge, 0, 1);
    Game game(edge);
    game.step();
    CHECK(game.grid().aliveCount() == 2);
}

void testObstaclesNeverChange() {
    Grid g(6, 6);
    g.setObstacle(2, 2, true);              // obstacle mort entouré de 3 vivantes
    g.setAlive(1, 1, true);
    g.setAlive(1, 2, true);
    g.setAlive(1, 3, true);
    g.setObstacle(4, 4, true);              // obstacle vivant isolé
    g.setAlive(4, 4, true);
    Game game(g);
    game.run(5);
    CHECK(!game.grid().isAlive(2, 2));
    CHECK(game.grid().isObstacle(2, 2));
    CHECK(game.grid().isAlive(4, 4));
}

void testStableDetection() {
    Game game(6, 6);
    Pattern::block().placeOn(game.grid(), 2, 2);
    CHECK(!game.isStable());
    game.step();
    CHECK(game.isStable());

    Game osc(7, 7);
    Pattern::blinker().placeOn(osc.grid(), 3, 2);
    osc.step();
    CHECK(!osc.isStable());
}

void testConsoleModeWritesFiles() {
    fs::path dir = fs::temp_directory_path() / "gol_test_out";
    fs::remove_all(dir);

    Game game(GridIO::load(dataFile("blinker_t0.txt")));
    ConsoleRenderer renderer(dir.string());
    Simulation simulation(game, renderer);
    simulation.setMaxIterations(5);
    Simulation::StopReason reason = simulation.run();

    CHECK(reason == Simulation::StopReason::MaxIterations);
    CHECK(renderer.filesWritten() == 6);  // itérations 0 à 5
    for (int i = 0; i <= 5; i++)
        CHECK(fs::exists(dir / ("iteration_" + std::to_string(i) + ".txt")));
    CHECK(GridIO::load((dir / "iteration_1.txt").string()) ==
          GridIO::load(dataFile("blinker_t1.txt")));
    fs::remove_all(dir);
}

void testSimulationStopsWhenExtinct() {
    fs::path dir = fs::temp_directory_path() / "gol_test_extinct";
    Game game(5, 5);
    game.grid().setAlive(2, 2, true);
    ConsoleRenderer renderer(dir.string());
    Simulation simulation(game, renderer);
    CHECK(simulation.run() == Simulation::StopReason::Extinct);
    CHECK(game.generation() == 1);
    fs::remove_all(dir);
}

int main() {
    testGridBasics();
    testWrapAround();
    testNeighbors();
    testEquality();
    testBlinker();
    testBlockIsStable();
    testGliderMoves();
    testLonelyCellDies();
    testRuleTable();
    testCellStatesPolymorphism();
    testHighLifeRuleInGame();
    testParallelMatchesSequential();
    testParseAndToString();
    testInvalidFiles();
    testOutputDirectoryName();
    testCheckIterationFromFiles();
    testGliderCrossesTorus();
    testNonToricBorders();
    testObstaclesNeverChange();
    testStableDetection();
    testConsoleModeWritesFiles();
    testSimulationStopsWhenExtinct();

    if (failures == 0)
        std::cout << "All tests passed.\n";
    else
        std::cout << failures << " check(s) failed.\n";
    return failures == 0 ? 0 : 1;
}
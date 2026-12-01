#include "Game.h"
#include <algorithm>
#include <thread>
#include <vector>

namespace {
// En dessous de cette taille, créer des threads coûte plus cher que le calcul.
const long kParallelThreshold = 40000;
}

Game::Game(int rows, int cols) : Game(Grid(rows, cols)) {}

Game::Game(const Grid& initial) : Game(initial, std::make_unique<ConwayRule>()) {}

Game::Game(const Grid& initial, std::unique_ptr<Rule> rule)
    : grid_(initial), rule_(std::move(rule)), generation_(0), stable_(false), threadCount_(0) {}

Grid& Game::grid() { return grid_; }
const Grid& Game::grid() const { return grid_; }

const Rule& Game::rule() const { return *rule_; }
void Game::setRule(std::unique_ptr<Rule> rule) { rule_ = std::move(rule); }

void Game::setThreadCount(unsigned count) { threadCount_ = count; }

int Game::generation() const { return generation_; }
bool Game::isStable() const { return stable_; }

void Game::computeRows(const Grid& current, Grid& next, int firstRow, int lastRow) const {
    for (int r = firstRow; r < lastRow; r++) {
        for (int c = 0; c < current.cols(); c++) {
            const Cell& cell = current.cell(r, c);
            // Polymorphisme : l'état de la cellule décide de son état suivant
            // (un obstacle se renvoie lui-même, les autres appliquent la règle).
            next.cell(r, c).setState(cell.state().next(*rule_, current.countNeighbors(r, c)));
        }
    }
}

void Game::step() {
    // La génération suivante est calculée dans une nouvelle grille pour que
    // toutes les cellules évoluent en même temps à partir de l'état courant.
    Grid next = grid_;

    unsigned threads = threadCount_;
    if (threads == 0) {
        long size = static_cast<long>(grid_.rows()) * grid_.cols();
        threads = size >= kParallelThreshold ? std::max(1u, std::thread::hardware_concurrency()) : 1u;
    }
    threads = std::min<unsigned>(threads, static_cast<unsigned>(grid_.rows()));

    if (threads <= 1) {
        computeRows(grid_, next, 0, grid_.rows());
    } else {
        // Chaque thread calcule une bande de lignes : les écritures portent sur
        // des cellules différentes, donc aucun verrou n'est nécessaire.
        std::vector<std::thread> workers;
        int band = (grid_.rows() + static_cast<int>(threads) - 1) / static_cast<int>(threads);
        for (unsigned t = 0; t < threads; t++) {
            int first = static_cast<int>(t) * band;
            int last = std::min(grid_.rows(), first + band);
            if (first >= last) break;
            workers.emplace_back(&Game::computeRows, this, std::cref(grid_), std::ref(next), first, last);
        }
        for (std::thread& w : workers) w.join();
    }

    stable_ = (next == grid_);
    grid_ = std::move(next);
    generation_++;
}

void Game::run(int iterations) {
    for (int i = 0; i < iterations; i++) step();
}

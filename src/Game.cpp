#include "Game.h"

Game::Game(int rows, int cols)
    : grid_(rows, cols), generation_(0), stable_(false) {}

Game::Game(const Grid& initial)
    : grid_(initial), generation_(0), stable_(false) {}

Grid& Game::grid() { return grid_; }
const Grid& Game::grid() const { return grid_; }

int Game::generation() const { return generation_; }
bool Game::isStable() const { return stable_; }

bool Game::nextState(bool alive, int neighbors) {
    if (alive) return neighbors == 2 || neighbors == 3;
    return neighbors == 3;
}

void Game::step() {
    // On calcule la génération suivante dans une nouvelle grille pour que
    // toutes les cellules évoluent en même temps à partir de l'état courant.
    Grid next = grid_;

    for (int r = 0; r < grid_.rows(); r++) {
        for (int c = 0; c < grid_.cols(); c++) {
            if (grid_.isObstacle(r, c)) continue;  // un obstacle ne change jamais
            int n = grid_.countNeighbors(r, c);
            next.setAlive(r, c, nextState(grid_.isAlive(r, c), n));
        }
    }

    stable_ = (next == grid_);
    grid_ = next;
    generation_++;
}

void Game::run(int iterations) {
    for (int i = 0; i < iterations; i++) step();
}

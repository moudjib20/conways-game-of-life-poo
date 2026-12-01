#include "Grid.h"
#include <iostream>
#include <random>
#include <stdexcept>

Grid::Grid(int rows, int cols, bool toric)
    : rows_(rows), cols_(cols), toric_(toric) {
    if (rows <= 0 || cols <= 0)
        throw std::invalid_argument("La grille doit avoir au moins une ligne et une colonne");
    cells_.resize(static_cast<size_t>(rows) * cols);
}

int Grid::rows() const { return rows_; }
int Grid::cols() const { return cols_; }

bool Grid::isToric() const { return toric_; }
void Grid::setToric(bool toric) { toric_ = toric; }

bool Grid::normalize(int& r, int& c) const {
    if (toric_) {
        r = ((r % rows_) + rows_) % rows_;
        c = ((c % cols_) + cols_) % cols_;
        return true;
    }
    return r >= 0 && r < rows_ && c >= 0 && c < cols_;
}

const Cell& Grid::cell(int r, int c) const {
    if (!normalize(r, c)) throw std::out_of_range("Cellule hors de la grille");
    return cells_[static_cast<size_t>(r) * cols_ + c];
}

Cell& Grid::cell(int r, int c) {
    if (!normalize(r, c)) throw std::out_of_range("Cellule hors de la grille");
    return cells_[static_cast<size_t>(r) * cols_ + c];
}

bool Grid::isAlive(int r, int c) const {
    if (!normalize(r, c)) return false;  // hors grille = cellule morte
    return cells_[static_cast<size_t>(r) * cols_ + c].isAlive();
}

void Grid::setAlive(int r, int c, bool alive) {
    if (!normalize(r, c)) return;
    Cell& target = cells_[static_cast<size_t>(r) * cols_ + c];
    target.setState(CellState::of(alive, target.isObstacle()));
}

bool Grid::isObstacle(int r, int c) const {
    if (!normalize(r, c)) return false;
    return cells_[static_cast<size_t>(r) * cols_ + c].isObstacle();
}

void Grid::setObstacle(int r, int c, bool obstacle) {
    if (!normalize(r, c)) return;
    Cell& target = cells_[static_cast<size_t>(r) * cols_ + c];
    target.setState(CellState::of(target.isAlive(), obstacle));
}

int Grid::countNeighbors(int r, int c) const {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            if (isAlive(r + dr, c + dc)) count++;
        }
    }
    return count;
}

void Grid::print() const {
    for (int r = 0; r < rows_; r++) {
        for (int c = 0; c < cols_; c++) {
            const Cell& cl = cells_[static_cast<size_t>(r) * cols_ + c];
            if (cl.isObstacle())
                std::cout << (cl.isAlive() ? "\033[94m@\033[0m" : "\033[94mX\033[0m");
            else if (cl.isAlive())
                std::cout << "\033[92m#\033[0m";
            else
                std::cout << "\033[90m.\033[0m";
        }
        std::cout << '\n';
    }
}

bool Grid::operator==(const Grid& other) const {
    return rows_ == other.rows_ && cols_ == other.cols_ && cells_ == other.cells_;
}

bool Grid::operator!=(const Grid& other) const { return !(*this == other); }

int Grid::aliveCount() const {
    int count = 0;
    for (const Cell& cl : cells_)
        if (cl.isAlive()) count++;
    return count;
}

void Grid::randomize(double density) {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    for (Cell& cl : cells_)
        if (!cl.isObstacle()) cl.setState(CellState::of(dist(rng) < density, false));
}

void Grid::clear() {
    for (Cell& cl : cells_)
        if (!cl.isObstacle()) cl.setState(DeadState::instance());
}

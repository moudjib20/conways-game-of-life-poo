#pragma once
#include "Cell.h"
#include <vector>

// Grille du jeu de la vie : un tableau de cellules (Cell) stocké ligne par
// ligne dans un seul std::vector, pour un accès rapide en mémoire.
class Grid {
public:
    Grid(int rows, int cols, bool toric = true);

    int rows() const;
    int cols() const;

    bool isToric() const;
    void setToric(bool toric);

    bool isAlive(int r, int c) const;
    void setAlive(int r, int c, bool alive);

    bool isObstacle(int r, int c) const;
    const Cell& cell(int r, int c) const;
    Cell& cell(int r, int c);
    void setObstacle(int r, int c, bool obstacle);

    int countNeighbors(int r, int c) const;
    void print() const;
    bool operator==(const Grid& other) const;
    bool operator!=(const Grid& other) const;
    int aliveCount() const;
    void randomize(double density);
    void clear();

private:
    // Ramène (r, c) dans la grille. Renvoie false si la case est hors
    // de la grille (uniquement possible quand la grille n'est pas torique).
    bool normalize(int& r, int& c) const;

    int rows_;
    int cols_;
    bool toric_;
    std::vector<Cell> cells_;  // taille rows_ * cols_
};

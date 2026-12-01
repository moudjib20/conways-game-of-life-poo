#pragma once
#include <vector>

// Grille du jeu de la vie : stocke l'état (vivante / morte) de chaque cellule,
// ainsi que les cellules obstacles dont l'état ne change jamais.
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
    std::vector<std::vector<bool>> cells_;
    std::vector<std::vector<bool>> obstacles_;
};

#pragma once
#include "Grid.h"

// Applique les règles de Conway à une grille et compte les générations.
class Game {
public:
    Game(int rows, int cols);
    explicit Game(const Grid& initial);

    Grid& grid();
    const Grid& grid() const;

    void step();
    void run(int iterations);
    int generation() const;

    // Vrai si la dernière itération n'a rien changé (configuration stable).
    bool isStable() const;

    // Règle de Conway pour une cellule, isolée pour pouvoir être testée seule.
    static bool nextState(bool alive, int neighbors);

private:
    Grid grid_;
    int generation_;
    bool stable_;
};

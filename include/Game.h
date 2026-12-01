#pragma once
#include "Grid.h"
#include "Rule.h"
#include <memory>

// Fait évoluer une grille génération par génération selon une règle.
class Game {
public:
    Game(int rows, int cols);
    explicit Game(const Grid& initial);
    Game(const Grid& initial, std::unique_ptr<Rule> rule);

    Grid& grid();
    const Grid& grid() const;

    const Rule& rule() const;
    void setRule(std::unique_ptr<Rule> rule);

    // Nombre de threads utilisés pour calculer une génération
    // (0 = automatique selon la machine et la taille de la grille).
    void setThreadCount(unsigned count);

    void step();
    void run(int iterations);
    int generation() const;

    // Vrai si la dernière itération n'a rien changé (configuration stable).
    bool isStable() const;

private:
    void computeRows(const Grid& current, Grid& next, int firstRow, int lastRow) const;

    Grid grid_;
    std::unique_ptr<Rule> rule_;
    int generation_;
    bool stable_;
    unsigned threadCount_;
};

#include "Rule.h"

bool ConwayRule::nextAlive(bool alive, int neighbors) const {
    if (alive) return neighbors == 2 || neighbors == 3;
    return neighbors == 3;
}

std::string ConwayRule::name() const { return "Conway (B3/S23)"; }

bool HighLifeRule::nextAlive(bool alive, int neighbors) const {
    if (alive) return neighbors == 2 || neighbors == 3;
    return neighbors == 3 || neighbors == 6;
}

std::string HighLifeRule::name() const { return "HighLife (B36/S23)"; }

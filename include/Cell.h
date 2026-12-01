#pragma once
#include "CellState.h"

// Une case de la grille. Elle délègue son comportement à son état.
class Cell {
public:
    Cell() : state_(&DeadState::instance()) {}

    bool isAlive() const { return state_->isAlive(); }
    bool isObstacle() const { return state_->isObstacle(); }

    const CellState& state() const { return *state_; }
    void setState(const CellState& state) { state_ = &state; }

    bool operator==(const Cell& other) const { return state_ == other.state_; }
    bool operator!=(const Cell& other) const { return state_ != other.state_; }

private:
    const CellState* state_;  // pointe vers un état partagé, jamais nul
};

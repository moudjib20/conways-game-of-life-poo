#include "CellState.h"
#include "Rule.h"

const CellState& CellState::next(const Rule& rule, int neighbors) const {
    if (rule.nextAlive(isAlive(), neighbors)) return AliveState::instance();
    return DeadState::instance();
}

const CellState& CellState::of(bool alive, bool obstacle) {
    if (obstacle) return alive ? static_cast<const CellState&>(ObstacleState::alive())
                               : static_cast<const CellState&>(ObstacleState::dead());
    return alive ? static_cast<const CellState&>(AliveState::instance())
                 : static_cast<const CellState&>(DeadState::instance());
}

const AliveState& AliveState::instance() {
    static const AliveState state;
    return state;
}

const DeadState& DeadState::instance() {
    static const DeadState state;
    return state;
}

const CellState& ObstacleState::next(const Rule&, int) const { return *this; }

const ObstacleState& ObstacleState::alive() {
    static const ObstacleState state(true);
    return state;
}

const ObstacleState& ObstacleState::dead() {
    static const ObstacleState state(false);
    return state;
}

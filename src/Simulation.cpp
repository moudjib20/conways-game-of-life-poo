#include "Simulation.h"

Simulation::Simulation(Game& game, Renderer& renderer)
    : game_(game), renderer_(renderer), maxIterations_(100), stopWhenStable_(true) {}

void Simulation::setMaxIterations(int maxIterations) { maxIterations_ = maxIterations; }
void Simulation::setStopWhenStable(bool stop) { stopWhenStable_ = stop; }

Simulation::StopReason Simulation::run() {
    renderer_.render(game_);  // génération 0 = état initial

    while (renderer_.isOpen()) {
        if (maxIterations_ >= 0 && game_.generation() >= maxIterations_)
            return StopReason::MaxIterations;

        renderer_.processInput(game_);
        if (!renderer_.isOpen()) break;

        if (!renderer_.isPaused()) {
            game_.step();
            renderer_.render(game_);

            if (stopWhenStable_) {
                if (game_.grid().aliveCount() == 0) return StopReason::Extinct;
                if (game_.isStable()) return StopReason::Stable;
            }
        } else {
            renderer_.render(game_);
        }
        renderer_.wait();
    }
    return StopReason::Closed;
}

bool Simulation::checkIteration(const Grid& initial, int t, const Grid& expected) {
    Game game(initial);
    game.run(t);
    return game.grid() == expected;
}

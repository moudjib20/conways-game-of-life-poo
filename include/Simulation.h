#pragma once
#include "Game.h"
#include "Renderer.h"

// Boucle principale : fait évoluer un Game et l'envoie à un Renderer.
class Simulation {
public:
    enum class StopReason { MaxIterations, Extinct, Stable, Closed };

    Simulation(Game& game, Renderer& renderer);

    // maxIterations < 0 : pas de limite (mode graphique).
    void setMaxIterations(int maxIterations);
    void setStopWhenStable(bool stop);

    StopReason run();

    // Fonction de test : vrai si la grille obtenue après t itérations à partir
    // de "initial" est identique à "expected".
    static bool checkIteration(const Grid& initial, int t, const Grid& expected);

private:
    Game& game_;
    Renderer& renderer_;
    int maxIterations_;
    bool stopWhenStable_;
};

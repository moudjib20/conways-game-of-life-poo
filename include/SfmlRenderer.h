#pragma once
#include "Renderer.h"
#include <SFML/Graphics.hpp>

// Mode graphique avec SFML (version 2.5 / 2.6).
//
// Commandes :
//   Espace        pause / reprise
//   Droite        avance d'une génération (en pause)
//   Haut / Bas    accélère / ralentit
//   Clic gauche   ajoute ou retire une cellule vivante
//   Clic droit    ajoute ou retire un obstacle
//   G B L K       place un glider, un blinker, un vaisseau (LWSS), un bloc sous la souris
//   R / C         grille aléatoire / grille vide
//   T             active ou désactive la grille torique
//   Échap         quitte
class SfmlRenderer : public Renderer {
public:
    SfmlRenderer(int rows, int cols, int delayMs = 100);

    void render(const Game& game) override;
    bool isOpen() const override;
    void processInput(Game& game) override;
    bool isPaused() const override;
    void wait() override;

private:
    bool mouseCell(int& r, int& c) const;

    sf::RenderWindow window_;
    float cellSize_;
    int delayMs_;
    bool paused_;
};

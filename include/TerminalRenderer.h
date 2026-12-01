#pragma once
#include "Renderer.h"

// Animation en couleurs dans le terminal (affichage d'origine du projet).
class TerminalRenderer : public Renderer {
public:
    explicit TerminalRenderer(int delayMs = 100);

    void render(const Game& game) override;
    void wait() override;

private:
    int delayMs_;
};

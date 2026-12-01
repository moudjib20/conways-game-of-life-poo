#include "TerminalRenderer.h"
#include <chrono>
#include <iostream>
#include <thread>

TerminalRenderer::TerminalRenderer(int delayMs) : delayMs_(delayMs) {}

void TerminalRenderer::render(const Game& game) {
    std::cout << "\033[H\033[J";  // efface l'écran
    std::cout << "Generation " << game.generation()
              << "  Alive: " << game.grid().aliveCount() << "\n";
    game.grid().print();
    std::cout << std::flush;
}

void TerminalRenderer::wait() {
    std::this_thread::sleep_for(std::chrono::milliseconds(delayMs_));
}

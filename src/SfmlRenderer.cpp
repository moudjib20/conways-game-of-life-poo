#include "SfmlRenderer.h"
#include "Pattern.h"
#include <algorithm>
#include <string>

namespace {
const int kMaxWindowSize = 900;

float computeCellSize(int rows, int cols) {
    int size = std::min(kMaxWindowSize / cols, kMaxWindowSize / rows);
    return static_cast<float>(std::max(size, 2));
}
}  // namespace

SfmlRenderer::SfmlRenderer(int rows, int cols, int delayMs)
    : cellSize_(computeCellSize(rows, cols)), delayMs_(delayMs), paused_(false) {
    window_.create(sf::VideoMode(static_cast<unsigned>(cols * cellSize_),
                                 static_cast<unsigned>(rows * cellSize_)),
                   "Jeu de la vie", sf::Style::Titlebar | sf::Style::Close);
}

bool SfmlRenderer::isOpen() const { return window_.isOpen(); }
bool SfmlRenderer::isPaused() const { return paused_; }

void SfmlRenderer::wait() { sf::sleep(sf::milliseconds(paused_ ? 30 : delayMs_)); }

bool SfmlRenderer::mouseCell(int& r, int& c) const {
    sf::Vector2i pos = sf::Mouse::getPosition(window_);
    sf::Vector2u size = window_.getSize();
    if (pos.x < 0 || pos.y < 0 || pos.x >= (int)size.x || pos.y >= (int)size.y) return false;
    r = static_cast<int>(pos.y / cellSize_);
    c = static_cast<int>(pos.x / cellSize_);
    return true;
}

void SfmlRenderer::processInput(Game& game) {
    sf::Event event;
    Grid& grid = game.grid();
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
        } else if (event.type == sf::Event::MouseButtonPressed) {
            int r, c;
            if (!mouseCell(r, c)) continue;
            if (event.mouseButton.button == sf::Mouse::Left)
                grid.setAlive(r, c, !grid.isAlive(r, c));
            else if (event.mouseButton.button == sf::Mouse::Right)
                grid.setObstacle(r, c, !grid.isObstacle(r, c));
        } else if (event.type == sf::Event::KeyPressed) {
            int r = 0, c = 0;
            bool onGrid = mouseCell(r, c);
            switch (event.key.code) {
                case sf::Keyboard::Escape: window_.close(); break;
                case sf::Keyboard::Space: paused_ = !paused_; break;
                case sf::Keyboard::Right: if (paused_) game.step(); break;
                case sf::Keyboard::Up: delayMs_ = std::max(10, delayMs_ / 2); break;
                case sf::Keyboard::Down: delayMs_ = std::min(2000, delayMs_ * 2); break;
                case sf::Keyboard::R: grid.randomize(0.3); break;
                case sf::Keyboard::C: grid.clear(); break;
                case sf::Keyboard::T: grid.setToric(!grid.isToric()); break;
                case sf::Keyboard::G: if (onGrid) Pattern::glider().placeOn(grid, r, c); break;
                case sf::Keyboard::B: if (onGrid) Pattern::blinker().placeOn(grid, r, c); break;
                case sf::Keyboard::L: if (onGrid) Pattern::lwss().placeOn(grid, r, c); break;
                case sf::Keyboard::K: if (onGrid) Pattern::block().placeOn(grid, r, c); break;
                default: break;
            }
        }
    }
}

void SfmlRenderer::render(const Game& game) {
    if (!window_.isOpen()) return;
    const Grid& grid = game.grid();

    window_.clear(sf::Color(20, 20, 24));
    sf::RectangleShape cell(sf::Vector2f(cellSize_ - 1.f, cellSize_ - 1.f));
    for (int r = 0; r < grid.rows(); r++) {
        for (int c = 0; c < grid.cols(); c++) {
            bool alive = grid.isAlive(r, c);
            bool obstacle = grid.isObstacle(r, c);
            if (!alive && !obstacle) continue;
            if (obstacle)
                cell.setFillColor(alive ? sf::Color(90, 140, 255) : sf::Color(70, 70, 90));
            else
                cell.setFillColor(sf::Color(80, 220, 120));
            cell.setPosition(c * cellSize_, r * cellSize_);
            window_.draw(cell);
        }
    }
    window_.display();

    std::string title = "Jeu de la vie - generation " + std::to_string(game.generation()) +
                        " - vivantes : " + std::to_string(grid.aliveCount()) +
                        " - " + std::to_string(delayMs_) + " ms" +
                        (paused_ ? " - PAUSE" : "") + (grid.isToric() ? "" : " - non torique");
    window_.setTitle(title);
}

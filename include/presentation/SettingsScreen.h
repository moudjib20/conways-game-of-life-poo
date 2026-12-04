#pragma once
#include "metier/Game.h"
#include "metier/GameSettings.h"
#include <SFML/Graphics.hpp>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Everything the player chooses before the game starts (window version).
struct GuiSettings {
    GameSettings game;          // mode, size, wrap, file
    int delayMs = 100;          // speed
    int maxGenerations = 30;    // limit (number of generations, 10-5000), not the speed
};

// Presentation layer: settings screen shown in an SFML window before the game.
// The player chooses with the mouse (and types the file path); "Play" or Enter starts.
// The game itself is built by GameFactory (business layer): a wrong file is shown here
// in red and the player can fix it.
class SettingsScreen {
public:
    explicit SettingsScreen(const GuiSettings& initial);

    // Shows the screen until the player clicks "Play" with correct settings (returns the game)
    // or closes the window (returns std::nullopt). result receives the chosen settings.
    std::optional<Game> run(GuiSettings& result);

private:
    struct Button {
        sf::FloatRect area;
        std::function<void()> action;
    };

    void draw();
    void label(const std::string& text, float x, float y, unsigned size = 18,
               sf::Color color = sf::Color(230, 230, 230));
    void button(const std::string& text, float x, float y, float w, bool selected, bool enabled,
                std::function<void()> action);
    void numberRow(const std::string& name, float y, int& value, int min, int max, int step,
                   int bigStep, bool enabled);
    void click(float x, float y);
    void typeChar(char32_t c);
    std::optional<Game> tryStart();

    GuiSettings s_;
    sf::RenderWindow window_;
    sf::Font font_;
    std::vector<Button> buttons_;   // clickable areas of the last drawn frame
    bool editingPath_ = false;      // the file path box has the keyboard
    std::string error_;             // message shown in red (wrong file...)
    bool startRequested_ = false;
};

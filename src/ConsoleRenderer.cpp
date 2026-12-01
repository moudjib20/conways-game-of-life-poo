#include "ConsoleRenderer.h"
#include "GridIO.h"
#include <filesystem>

namespace fs = std::filesystem;

ConsoleRenderer::ConsoleRenderer(const std::string& outputDirectory)
    : outputDirectory_(outputDirectory), filesWritten_(0) {
    fs::create_directories(outputDirectory_);
}

void ConsoleRenderer::render(const Game& game) {
    fs::path file = fs::path(outputDirectory_) /
                    ("iteration_" + std::to_string(game.generation()) + ".txt");
    GridIO::save(game.grid(), file.string());
    filesWritten_++;
}

const std::string& ConsoleRenderer::outputDirectory() const { return outputDirectory_; }
int ConsoleRenderer::filesWritten() const { return filesWritten_; }

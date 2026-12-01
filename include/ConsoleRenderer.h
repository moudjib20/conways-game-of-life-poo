#pragma once
#include "Renderer.h"
#include <string>

// Mode console : chaque génération est écrite dans un fichier
// <dossier>/iteration_<n>.txt, au même format que le fichier d'entrée.
class ConsoleRenderer : public Renderer {
public:
    explicit ConsoleRenderer(const std::string& outputDirectory);

    void render(const Game& game) override;

    const std::string& outputDirectory() const;
    int filesWritten() const;

private:
    std::string outputDirectory_;
    int filesWritten_;
};

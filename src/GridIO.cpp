#include "GridIO.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

Grid GridIO::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Impossible d'ouvrir le fichier : " + path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    return parse(buffer.str());
}

Grid GridIO::parse(const std::string& content) {
    std::istringstream in(content);
    int rows = 0, cols = 0;
    if (!(in >> rows >> cols) || rows <= 0 || cols <= 0)
        throw std::runtime_error("En-tete invalide : il faut \"<lignes> <colonnes>\"");

    Grid grid(rows, cols);
    char ch;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (!(in >> ch))  // >> saute automatiquement les espaces
                throw std::runtime_error("Fichier incomplet : il manque des cellules");
            switch (ch) {
                case '0': break;
                case '1': grid.setAlive(r, c, true); break;
                case '2': grid.setObstacle(r, c, true); break;
                case '3': grid.setObstacle(r, c, true); grid.setAlive(r, c, true); break;
                default:
                    throw std::runtime_error(std::string("Caractere invalide dans la grille : ") + ch);
            }
        }
    }
    return grid;
}

std::string GridIO::toString(const Grid& grid) {
    std::ostringstream out;
    out << grid.rows() << ' ' << grid.cols() << '\n';
    for (int r = 0; r < grid.rows(); r++) {
        for (int c = 0; c < grid.cols(); c++) {
            int value = (grid.isAlive(r, c) ? 1 : 0) + (grid.isObstacle(r, c) ? 2 : 0);
            out << value << (c + 1 < grid.cols() ? " " : "");
        }
        out << '\n';
    }
    return out.str();
}

void GridIO::save(const Grid& grid, const std::string& path) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Impossible d'ecrire le fichier : " + path);
    out << toString(grid);
}

std::string GridIO::outputDirectoryFor(const std::string& inputPath) {
    fs::path p(inputPath);
    return (p.parent_path() / (p.stem().string() + "_out")).string();
}

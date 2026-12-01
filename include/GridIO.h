#pragma once
#include "Grid.h"
#include <string>

// Lecture et écriture des grilles dans des fichiers texte.
//
// Format : la première ligne contient le nombre de lignes puis le nombre de
// colonnes, ensuite une valeur par cellule (séparées ou non par des espaces) :
//   0 = morte, 1 = vivante, 2 = obstacle mort, 3 = obstacle vivant.
class GridIO {
public:
    static Grid load(const std::string& path);
    static Grid parse(const std::string& content);

    static void save(const Grid& grid, const std::string& path);
    static std::string toString(const Grid& grid);

    // "exemples/glider.txt" -> "exemples/glider_out"
    static std::string outputDirectoryFor(const std::string& inputPath);
};

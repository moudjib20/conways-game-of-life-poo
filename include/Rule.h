#pragma once
#include <string>

// Hiérarchie des règles de calcul, indépendante de la grille et des cellules :
// on peut changer de règle sans toucher au reste du programme.
class Rule {
public:
    virtual ~Rule() = default;

    // Vrai si une cellule (vivante ou non) avec "neighbors" voisines
    // vivantes doit être vivante à la génération suivante.
    virtual bool nextAlive(bool alive, int neighbors) const = 0;
    virtual std::string name() const = 0;
};

// Règle classique de Conway (B3/S23).
class ConwayRule : public Rule {
public:
    bool nextAlive(bool alive, int neighbors) const override;
    std::string name() const override;
};

// Variante HighLife (B36/S23) : montre qu'une nouvelle règle s'ajoute
// simplement par héritage.
class HighLifeRule : public Rule {
public:
    bool nextAlive(bool alive, int neighbors) const override;
    std::string name() const override;
};

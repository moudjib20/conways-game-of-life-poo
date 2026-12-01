#pragma once

class Rule;

// Hiérarchie des états d'une cellule (polymorphisme d'héritage).
// Chaque état concret existe en un seul exemplaire partagé par toutes les
// cellules (patron poids-mouche) : une cellule ne stocke qu'un pointeur.
class CellState {
public:
    virtual ~CellState() = default;

    virtual bool isAlive() const = 0;
    virtual bool isObstacle() const { return false; }

    // État à la génération suivante. Par défaut on applique la règle ;
    // un obstacle redéfinit cette méthode pour ne jamais changer.
    virtual const CellState& next(const Rule& rule, int neighbors) const;

    // Renvoie l'état normal ou obstacle correspondant.
    static const CellState& of(bool alive, bool obstacle);
};

class AliveState : public CellState {
public:
    bool isAlive() const override { return true; }
    static const AliveState& instance();
};

class DeadState : public CellState {
public:
    bool isAlive() const override { return false; }
    static const DeadState& instance();
};

// Cellule obstacle : vivante ou morte, son état ne change jamais.
class ObstacleState : public CellState {
public:
    explicit ObstacleState(bool alive) : alive_(alive) {}
    bool isAlive() const override { return alive_; }
    bool isObstacle() const override { return true; }
    const CellState& next(const Rule& rule, int neighbors) const override;

    static const ObstacleState& alive();
    static const ObstacleState& dead();

private:
    bool alive_;
};

#pragma once
#include "Game.h"

// Interface commune à tous les modes d'affichage (polymorphisme).
// La classe Simulation ne connaît que cette interface : on peut ajouter un
// nouveau mode sans modifier la boucle de simulation (principe ouvert/fermé).
class Renderer {
public:
    virtual ~Renderer() = default;

    // Affiche (ou enregistre) l'état courant du jeu.
    virtual void render(const Game& game) = 0;

    // Faux quand l'utilisateur a fermé l'affichage (fenêtre graphique).
    virtual bool isOpen() const { return true; }

    // Traite les actions de l'utilisateur (clavier, souris). Rien par défaut.
    virtual void processInput(Game& game) { (void)game; }

    // Vrai quand la simulation est en pause.
    virtual bool isPaused() const { return false; }

    // Attente entre deux générations. Aucune par défaut.
    virtual void wait() {}
};

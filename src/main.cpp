#include "ConsoleRenderer.h"
#include "Game.h"
#include "GridIO.h"
#include "Menu.h"
#include "Rule.h"
#include "Simulation.h"
#include "TerminalRenderer.h"
#ifdef GOL_WITH_SFML
#include "SfmlRenderer.h"
#endif
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

void printUsage(const char* program) {
    std::cout
        << "Utilisation :\n"
        << "  " << program << "                         menu interactif dans le terminal\n"
        << "  " << program << " <fichier> [options]     charge la grille depuis un fichier\n\n"
        << "Options :\n"
        << "  --mode console|graphique|terminal   (defaut : console)\n"
        << "  --iterations N    nombre d'iterations en mode console/terminal (defaut : 100)\n"
        << "  --delai MS        duree d'une iteration en ms (defaut : 100)\n"
        << "  --non-torique     les bords de la grille ne se rejoignent pas\n"
        << "  --regle conway|highlife   regle de calcul (defaut : conway)\n";
}

const char* reasonText(Simulation::StopReason reason) {
    switch (reason) {
        case Simulation::StopReason::Extinct: return "toutes les cellules sont mortes";
        case Simulation::StopReason::Stable: return "la grille ne change plus";
        case Simulation::StopReason::Closed: return "fenetre fermee";
        default: return "nombre d'iterations atteint";
    }
}

// Comportement d'origine : menu puis animation dans le terminal.
int runInteractiveMenu() {
    Game game(20, 40);
    int mode = Menu::chooseMode();
    Menu::setup(game, mode);

    TerminalRenderer renderer(100);
    Simulation simulation(game, renderer);
    simulation.setMaxIterations(500);
    Simulation::StopReason reason = simulation.run();
    std::cout << "Arret a la generation " << game.generation() << " : " << reasonText(reason) << ".\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) return runInteractiveMenu();

    std::string file;
    std::string mode = "console";
    int iterations = 100;
    int delayMs = 100;
    bool toric = true;
    std::string ruleName = "conway";

    try {
        for (int i = 1; i < argc; i++) {
            std::string arg = argv[i];
            auto next = [&]() -> std::string {
                if (i + 1 >= argc) throw std::invalid_argument("Valeur manquante apres " + arg);
                return argv[++i];
            };
            if (arg == "-h" || arg == "--help") { printUsage(argv[0]); return 0; }
            else if (arg == "--mode") mode = next();
            else if (arg == "--iterations") iterations = std::stoi(next());
            else if (arg == "--delai") delayMs = std::stoi(next());
            else if (arg == "--non-torique") toric = false;
            else if (arg == "--regle") ruleName = next();
            else if (!arg.empty() && arg[0] == '-') throw std::invalid_argument("Option inconnue : " + arg);
            else file = arg;
        }
        if (file.empty()) throw std::invalid_argument("Aucun fichier d'entree");

        Grid initial = GridIO::load(file);
        initial.setToric(toric);
        std::unique_ptr<Rule> rule;
        if (ruleName == "conway") rule = std::make_unique<ConwayRule>();
        else if (ruleName == "highlife") rule = std::make_unique<HighLifeRule>();
        else throw std::invalid_argument("Regle inconnue : " + ruleName);
        Game game(initial, std::move(rule));

        if (mode == "console") {
            ConsoleRenderer renderer(GridIO::outputDirectoryFor(file));
            Simulation simulation(game, renderer);
            simulation.setMaxIterations(iterations);
            Simulation::StopReason reason = simulation.run();
            std::cout << renderer.filesWritten() << " fichier(s) ecrit(s) dans "
                      << renderer.outputDirectory() << " (" << reasonText(reason) << ").\n";
        } else if (mode == "terminal") {
            TerminalRenderer renderer(delayMs);
            Simulation simulation(game, renderer);
            simulation.setMaxIterations(iterations);
            Simulation::StopReason reason = simulation.run();
            std::cout << "Arret a la generation " << game.generation() << " : " << reasonText(reason) << ".\n";
        } else if (mode == "graphique") {
#ifdef GOL_WITH_SFML
            SfmlRenderer renderer(initial.rows(), initial.cols(), delayMs);
            Simulation simulation(game, renderer);
            simulation.setMaxIterations(-1);
            simulation.setStopWhenStable(false);
            simulation.run();
#else
            std::cerr << "Ce programme a ete compile sans SFML : mode graphique indisponible.\n";
            return 1;
#endif
        } else {
            throw std::invalid_argument("Mode inconnu : " + mode);
        }
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\n\n";
        printUsage(argv[0]);
        return 1;
    }
    return 0;
}

cmake_minimum_required(VERSION 3.16)
project(JeuDeLaVie LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Coeur du jeu, sans dépendance graphique : utilisé par le programme et les tests.
add_library(gol_core
    src/CellState.cpp
    src/Rule.cpp
    src/Grid.cpp
    src/Game.cpp
    src/Pattern.cpp
    src/Menu.cpp
    src/GridIO.cpp
    src/Simulation.cpp
    src/ConsoleRenderer.cpp
    src/TerminalRenderer.cpp
)
target_include_directories(gol_core PUBLIC include)

# Threads pour le calcul parallèle des générations.
find_package(Threads REQUIRED)
target_link_libraries(gol_core PUBLIC Threads::Threads)

add_executable(game src/main.cpp)
target_link_libraries(game PRIVATE gol_core)

# Mode graphique : activé seulement si SFML 2.5+ est installé.
find_package(SFML 2.5 COMPONENTS graphics window system QUIET)
if(SFML_FOUND)
    message(STATUS "SFML trouve : mode graphique active")
    target_sources(game PRIVATE src/SfmlRenderer.cpp)
    target_compile_definitions(game PRIVATE GOL_WITH_SFML)
    target_link_libraries(game PRIVATE sfml-graphics sfml-window sfml-system)
else()
    message(STATUS "SFML introuvable : seul le mode console sera disponible")
endif()

enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE gol_core)
target_compile_definitions(tests PRIVATE TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
add_test(NAME tests COMMAND tests)

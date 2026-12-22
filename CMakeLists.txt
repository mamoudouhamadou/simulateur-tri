cmake_minimum_required(VERSION 3.25)

project(simulateur_tri
    VERSION 0.1.0
    DESCRIPTION "Simulateur de centre de tri de colis"
    LANGUAGES CXX)

# Options du projet
option(TRI_TESTS "Compiler les tests GoogleTest" ${PROJECT_IS_TOP_LEVEL})
option(TRI_AVERTISSEMENTS_ERREURS "Traiter les avertissements comme des erreurs" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/Avertissements.cmake)

# Bibliothèque du domaine : tout le code métier, sans point d'entrée.
# Les tests, les benchmarks et l'exécutable de simulation s'y lient.
add_library(tri_noyau
    src/code_destination.cpp
    src/colis.cpp
    src/convoyeur.cpp
    src/echeancier.cpp
    src/generateur.cpp
    src/plan_de_tri.cpp
    src/simulation.cpp)
add_library(tri::noyau ALIAS tri_noyau)

target_include_directories(tri_noyau PUBLIC ${PROJECT_SOURCE_DIR}/include)
# Exiger C++20 par la cible (et non par une variable globale) :
# toute cible qui se lie à tri::noyau hérite de cette exigence.
target_compile_features(tri_noyau PUBLIC cxx_std_20)
set_target_properties(tri_noyau PROPERTIES CXX_EXTENSIONS OFF)
tri_activer_avertissements(tri_noyau)

if(TRI_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

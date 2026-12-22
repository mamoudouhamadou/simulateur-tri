cmake_minimum_required(VERSION 3.25)

project(simulateur_tri
    VERSION 1.0.0
    DESCRIPTION "Simulateur de centre de tri de colis"
    LANGUAGES CXX)

# Options du projet
option(TRI_TESTS "Compiler les tests GoogleTest" ${PROJECT_IS_TOP_LEVEL})
option(TRI_AVERTISSEMENTS_ERREURS "Traiter les avertissements comme des erreurs" OFF)
# Désactivés par défaut : une mesure n'a de sens qu'en mode optimisé
# (préréglage release).
option(TRI_BENCHMARKS "Compiler les benchmarks Google Benchmark" OFF)
# AddressSanitizer et UndefinedBehaviorSanitizer (GCC et Clang, sous Linux).
option(TRI_SANITIZERS "Instrumenter avec ASan et UBSan" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# C++ standard strict (-std=c++20 et non -std=gnu++20) pour toutes les
# cibles : du code portable entre GCC, Clang et MSVC.
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/Avertissements.cmake)
include(cmake/Sanitizers.cmake)

# Avant toute cible : les options s'appliquent aussi aux dépendances.
if(TRI_SANITIZERS)
    tri_activer_sanitizers()
endif()

# Bibliothèque du domaine : tout le code métier, sans point d'entrée.
# Les tests, les benchmarks et l'exécutable de simulation s'y lient.
add_library(tri_noyau
    src/code_destination.cpp
    src/colis.cpp
    src/convoyeur.cpp
    src/echeancier.cpp
    src/file_entree.cpp
    src/generateur.cpp
    src/metriques.cpp
    src/plan_de_tri.cpp
    src/simulation.cpp)
add_library(tri::noyau ALIAS tri_noyau)

target_include_directories(tri_noyau PUBLIC ${PROJECT_SOURCE_DIR}/include)
# Exiger C++20 par la cible (et non par une variable globale) :
# toute cible qui se lie à tri::noyau hérite de cette exigence.
target_compile_features(tri_noyau PUBLIC cxx_std_20)
tri_activer_avertissements(tri_noyau)

# Exécutable de comparaison des stratégies de file d'entrée.
add_executable(comparer_strategies apps/comparer_strategies.cpp)
target_link_libraries(comparer_strategies PRIVATE tri::noyau)
tri_activer_avertissements(comparer_strategies)

if(TRI_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(TRI_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

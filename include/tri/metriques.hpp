#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <vector>

#include "tri/simulation.hpp"
#include "tri/temps.hpp"

namespace tri {

// Mesures du temps de séjour (de l'arrivée à la goulotte) d'un groupe de colis.
struct MesuresSejour {
    std::size_t nombre = 0;
    Duree moyenne{};
    Duree p95{};  // 95 % des colis ont un séjour inférieur ou égal
    Duree maximum{};
};

struct Rapport {
    // Indexé par la valeur de Priorite : Economique, Standard, Express.
    std::array<MesuresSejour, 3> par_priorite{};
    MesuresSejour global{};
    std::size_t debordements = 0;
};

// Centile par la méthode du rang le plus proche : la plus petite valeur
// telle qu'au moins q × n valeurs lui sont inférieures ou égales.
// q dans ]0, 1] (0,95 pour le 95e centile).
//
// std::nth_element (sélection, O(n) en moyenne) plutôt qu'un tri complet
// (O(n log n)) : seul le k-ième élément nous intéresse. Les valeurs sont
// reçues par copie, car nth_element réordonne le vecteur.
//
// Lance std::invalid_argument si valeurs est vide ou si q est hors de ]0, 1].
[[nodiscard]] Duree centile(std::vector<Duree> valeurs, double q);

[[nodiscard]] Rapport analyser(std::span<const Livraison> livraisons);

}  // namespace tri

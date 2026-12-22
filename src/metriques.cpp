#include "tri/metriques.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace tri {

Duree centile(std::vector<Duree> valeurs, double q) {
    if (valeurs.empty()) {
        throw std::invalid_argument("centile d'un ensemble vide");
    }
    if (!(q > 0.0 && q <= 1.0)) {  // écrit ainsi pour rejeter aussi NaN
        throw std::invalid_argument("le centile doit etre dans ]0, 1]");
    }
    // Rang (1 à n) du centile, puis indice (0 à n - 1).
    const auto n = static_cast<double>(valeurs.size());
    const auto rang = static_cast<std::size_t>(std::ceil(q * n));
    const auto indice = static_cast<std::ptrdiff_t>(std::max<std::size_t>(rang, 1) - 1);

    // Après nth_element, l'élément à cet indice est celui qu'il y aurait
    // après un tri complet ; les autres sont seulement partitionnés autour.
    const auto cible = valeurs.begin() + indice;
    std::nth_element(valeurs.begin(), cible, valeurs.end());
    return *cible;
}

namespace {

MesuresSejour mesurer(std::vector<Duree> sejours) {
    if (sejours.empty()) {
        return {};
    }
    const Duree total = std::accumulate(sejours.begin(), sejours.end(), Duree::zero());
    MesuresSejour mesures;
    mesures.nombre = sejours.size();
    mesures.moyenne = total / static_cast<Duree::rep>(sejours.size());
    mesures.maximum = *std::ranges::max_element(sejours);
    mesures.p95 = centile(std::move(sejours), 0.95);
    return mesures;
}

}  // namespace

Rapport analyser(std::span<const Livraison> livraisons) {
    std::array<std::vector<Duree>, 3> par_priorite;
    std::vector<Duree> tous;
    tous.reserve(livraisons.size());

    Rapport rapport;
    for (const Livraison& livraison : livraisons) {
        const Duree sejour = livraison.livraison - livraison.arrivee;
        par_priorite[static_cast<std::size_t>(livraison.priorite)].push_back(sejour);
        tous.push_back(sejour);
        if (livraison.deborde) {
            ++rapport.debordements;
        }
    }

    for (std::size_t i = 0; i < par_priorite.size(); ++i) {
        rapport.par_priorite[i] = mesurer(std::move(par_priorite[i]));
    }
    rapport.global = mesurer(std::move(tous));
    return rapport;
}

}  // namespace tri

// Échéancier : modèle « hold », la référence pour mesurer une file
// d'événements de simulation.
//
// L'échéancier contient n événements ; chaque itération extrait le plus
// proche et en planifie un nouveau un peu plus tard. La taille reste n :
// on mesure le coût d'une opération en fonction de n, attendu en O(log n).

#include <benchmark/benchmark.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#include "alternatives.hpp"
#include "donnees.hpp"
#include "tri/echeancier.hpp"

namespace {

template <typename Echeancier>
void BM_Hold(benchmark::State& etat) {
    const auto n = static_cast<std::size_t>(etat.range(0));

    // Décalages aléatoires pré-tirés (0 à 1 s), réutilisés en boucle.
    std::mt19937_64 moteur(42);
    std::vector<tri::Duree> decalages(4'096);
    for (tri::Duree& decalage : decalages) {
        decalage = tri::Duree{static_cast<tri::Duree::rep>(moteur() % 1'000)};
    }

    // Charge utile réaliste : un événement d'arrivée transporte un colis.
    const tri::ContenuEvenement contenu = tri::ArriveeColis{tri::bench::un_colis(1)};

    Echeancier echeancier;
    for (std::size_t i = 0; i < n; ++i) {
        echeancier.planifier(tri::Instant{decalages[i % decalages.size()]}, contenu);
    }

    std::size_t i = 0;
    for (auto _ : etat) {
        auto prochain = echeancier.extraire();
        echeancier.planifier(prochain->instant + decalages[i], std::move(prochain->contenu));
        i = (i + 1 == decalages.size()) ? 0 : i + 1;
    }
    etat.SetItemsProcessed(etat.iterations());
    etat.SetComplexityN(etat.range(0));
}

// n : 64 à 262 144 événements en attente.
void tailles(benchmark::internal::Benchmark* benchmark) {
    benchmark->RangeMultiplier(8)->Range(64, 262'144)->Complexity(benchmark::oLogN);
}

}  // namespace

BENCHMARK(BM_Hold<tri::Echeancier>)->Name("Echeancier/tas_vector")->Apply(tailles);
BENCHMARK(BM_Hold<tri::alternatives::EcheancierPriorityQueue>)
    ->Name("Echeancier/priority_queue")
    ->Apply(tailles);
BENCHMARK(BM_Hold<tri::alternatives::EcheancierArbre>)->Name("Echeancier/set")->Apply(tailles);

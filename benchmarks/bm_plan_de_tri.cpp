// Table d'acheminement : recherche de la sortie d'un code.
//
// La table contient n codes associés ; les recherches portent sur les 3 600
// codes possibles, dans un ordre aléatoire fixé (codes connus et inconnus).

#include <benchmark/benchmark.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "alternatives.hpp"
#include "donnees.hpp"
#include "tri/plan_de_tri.hpp"

namespace {

constexpr tri::NumeroSortie rejet{63};

template <typename Plan>
Plan construire() {
    if constexpr (std::same_as<Plan, tri::PlanDeTri>) {
        return tri::PlanDeTri(64, rejet);
    } else {
        return Plan(rejet);
    }
}

template <typename Plan>
void BM_Recherche(benchmark::State& etat) {
    const auto n = static_cast<std::size_t>(etat.range(0));

    std::vector<tri::CodeDestination> codes = tri::bench::tous_les_codes();
    tri::bench::melanger(codes, 1);
    Plan plan = construire<Plan>();
    for (std::size_t i = 0; i < n; ++i) {
        plan.associer(codes[i], tri::NumeroSortie{static_cast<std::uint16_t>(i % 63)});
    }

    std::vector<tri::CodeDestination> recherches = tri::bench::tous_les_codes();
    tri::bench::melanger(recherches, 2);

    std::size_t i = 0;
    for (auto _ : etat) {
        // DoNotOptimize exige une variable (et non un temporaire) : le
        // compilateur doit croire qu'elle est lue, donc calculer sa valeur.
        tri::NumeroSortie sortie = plan.sortie_pour(recherches[i]);
        benchmark::DoNotOptimize(sortie);
        i = (i + 1 == recherches.size()) ? 0 : i + 1;
    }
    etat.SetItemsProcessed(etat.iterations());
}

// n : 8, 64, 512 et 3 600 codes associés (tous les codes possibles).
void tailles(benchmark::internal::Benchmark* benchmark) {
    for (const std::int64_t n : {8, 64, 512, 3'600}) {
        benchmark->Arg(n);
    }
}

}  // namespace

BENCHMARK(BM_Recherche<tri::PlanDeTri>)->Name("Plan/unordered_map")->Apply(tailles);
BENCHMARK(BM_Recherche<tri::alternatives::PlanArbre>)->Name("Plan/map")->Apply(tailles);
BENCHMARK(BM_Recherche<tri::alternatives::PlanVecteurTrie>)
    ->Name("Plan/vecteur_trie")
    ->Apply(tailles);
BENCHMARK(BM_Recherche<tri::alternatives::PlanTableDirecte>)
    ->Name("Plan/table_directe")
    ->Apply(tailles);

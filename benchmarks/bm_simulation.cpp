// Simulation complète : temps pour simuler n colis, par stratégie.
//
// Chaque colis produit trois événements, chacun en O(log n) dans
// l'échéancier : la complexité attendue est O(n log n).

#include <benchmark/benchmark.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "tri/convoyeur.hpp"
#include "tri/file_entree.hpp"
#include "tri/generateur.hpp"
#include "tri/plan_de_tri.hpp"
#include "tri/simulation.hpp"

namespace {

using namespace std::chrono_literals;

enum class Strategie { Fifo, Priorite, Vieillissement };

std::unique_ptr<tri::FileEntree> creer(Strategie strategie) {
    switch (strategie) {
        case Strategie::Fifo: return std::make_unique<tri::FileFifo>();
        case Strategie::Priorite: return std::make_unique<tri::FilePrioritaire>();
        case Strategie::Vieillissement:
            return std::make_unique<tri::FileAvecVieillissement>(30s);
    }
    return nullptr;
}

template <Strategie strategie>
void BM_Simulation(benchmark::State& etat) {
    const auto n = static_cast<std::size_t>(etat.range(0));

    // Charge de 95 % : une arrivée toutes les 526 ms pour 500 ms de traitement.
    const std::vector<tri::CodeDestination> destinations{
        tri::CodeDestination::depuis("G1V"), tri::CodeDestination::depuis("H2X"),
        tri::CodeDestination::depuis("J4K"), tri::CodeDestination::depuis("M5V")};
    const std::vector<tri::Colis> flux =
        tri::GenerateurColis({.graine = 2026, .intervalle_moyen = 526ms, .destinations = destinations})
            .generer(n);

    for (auto _ : etat) {
        tri::PlanDeTri plan(4, tri::NumeroSortie{3});
        plan.associer(destinations[0], tri::NumeroSortie{0});
        plan.associer(destinations[1], tri::NumeroSortie{1});
        plan.associer(destinations[2], tri::NumeroSortie{2});
        std::vector<tri::Convoyeur> convoyeurs(4, tri::Convoyeur(50, 20s));

        tri::Simulation simulation(std::move(plan), std::move(convoyeurs), 500ms,
                                   creer(strategie));
        for (const tri::Colis& colis : flux) {
            simulation.ajouter_arrivee(colis);
        }
        simulation.executer();
        std::size_t livres = simulation.statistiques().livres;
        benchmark::DoNotOptimize(livres);
    }
    etat.SetItemsProcessed(etat.iterations() * etat.range(0));  // colis par seconde
    etat.SetComplexityN(etat.range(0));
}

// n : 1 000 à 256 000 colis (tailles explicites : Range() insérerait aussi
// les puissances du multiplicateur, comme 1 024).
void tailles(benchmark::internal::Benchmark* benchmark) {
    for (const std::int64_t n : {1'000, 4'000, 16'000, 64'000, 256'000}) {
        benchmark->Arg(n);
    }
    benchmark->Unit(benchmark::kMillisecond)->Complexity(benchmark::oNLogN);
}

}  // namespace

BENCHMARK(BM_Simulation<Strategie::Fifo>)->Name("Simulation/fifo")->Apply(tailles);
BENCHMARK(BM_Simulation<Strategie::Priorite>)->Name("Simulation/priorite")->Apply(tailles);
BENCHMARK(BM_Simulation<Strategie::Vieillissement>)
    ->Name("Simulation/vieillissement")
    ->Apply(tailles);

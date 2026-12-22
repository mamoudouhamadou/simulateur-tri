// File FIFO bornée (convoyeur) : tampon circulaire (noyau), std::deque, liste chaînée.
//
// Régime établi : la file contient n colis ; chaque itération dépose un colis
// et en retire un. Les trois structures sont en O(1) : seule la constante
// diffère (allocations, localité mémoire).

#include <benchmark/benchmark.h>

#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>

#include "alternatives.hpp"
#include "donnees.hpp"
#include "tri/convoyeur.hpp"

namespace {

using namespace std::chrono_literals;

template <typename File>
File creer(std::size_t capacite) {
    if constexpr (std::same_as<File, tri::Convoyeur>) {
        return tri::Convoyeur(capacite, 1s);
    } else {
        return File(capacite);
    }
}

template <typename File>
void BM_DeposerRetirer(benchmark::State& etat) {
    const auto n = static_cast<std::size_t>(etat.range(0));
    File file = creer<File>(n + 1);
    for (std::size_t i = 0; i < n; ++i) {
        if (!file.deposer(tri::bench::un_colis(i))) {
            etat.SkipWithError("file pleine pendant le remplissage");
            return;
        }
    }

    const tri::Colis colis = tri::bench::un_colis(0);
    for (auto _ : etat) {
        bool accepte = file.deposer(colis);
        benchmark::DoNotOptimize(accepte);
        auto retire = file.retirer();
        benchmark::DoNotOptimize(retire);
    }
    etat.SetItemsProcessed(etat.iterations());
}

// n : 16, 256, 4 096 et 65 536 colis en file.
void tailles(benchmark::internal::Benchmark* benchmark) {
    benchmark->RangeMultiplier(16)->Range(16, 65'536);
}

}  // namespace

BENCHMARK(BM_DeposerRetirer<tri::Convoyeur>)
    ->Name("FileBornee/tampon_circulaire")
    ->Apply(tailles);
BENCHMARK(BM_DeposerRetirer<tri::alternatives::DequeBornee<tri::Colis>>)
    ->Name("FileBornee/deque")
    ->Apply(tailles);
BENCHMARK(BM_DeposerRetirer<tri::alternatives::ListeBornee<tri::Colis>>)
    ->Name("FileBornee/liste")
    ->Apply(tailles);

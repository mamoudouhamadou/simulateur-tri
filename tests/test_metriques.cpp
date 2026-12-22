#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

#include "tri/metriques.hpp"

using namespace std::chrono_literals;
using tri::Duree;
using tri::IdColis;
using tri::Instant;
using tri::Livraison;
using tri::NumeroSortie;
using tri::Priorite;

namespace {

std::vector<Duree> de_1_a_100_melanges() {
    std::vector<Duree> valeurs;
    for (int i = 100; i >= 1; --i) {
        valeurs.emplace_back(i);
    }
    return valeurs;
}

Livraison une_livraison(std::uint64_t id, Priorite priorite, std::chrono::milliseconds arrivee,
                        std::chrono::milliseconds livraison, bool deborde = false) {
    return Livraison{IdColis{id}, priorite, NumeroSortie{0}, Instant{arrivee}, Instant{livraison},
                     deborde};
}

}  // namespace

TEST(Centile, MethodeDuRangLePlusProche) {
    EXPECT_EQ(tri::centile(de_1_a_100_melanges(), 0.95), Duree{95});
    EXPECT_EQ(tri::centile(de_1_a_100_melanges(), 0.50), Duree{50});
    EXPECT_EQ(tri::centile(de_1_a_100_melanges(), 1.00), Duree{100});
    EXPECT_EQ(tri::centile(de_1_a_100_melanges(), 0.001), Duree{1});
}

TEST(Centile, ArrondiAuRangSuperieur) {
    // 10 valeurs : 0,95 × 10 = 9,5 → rang 10 → la plus grande.
    const std::vector<Duree> dix{1ms, 2ms, 3ms, 4ms, 5ms, 6ms, 7ms, 8ms, 9ms, 10ms};
    EXPECT_EQ(tri::centile(dix, 0.95), 10ms);
}

TEST(Centile, UneSeuleValeur) {
    EXPECT_EQ(tri::centile({42ms}, 0.95), 42ms);
}

TEST(Centile, RefuseUnEnsembleVideOuUnCentileHorsBornes) {
    EXPECT_THROW((void)tri::centile({}, 0.5), std::invalid_argument);
    EXPECT_THROW((void)tri::centile({1ms}, 0.0), std::invalid_argument);
    EXPECT_THROW((void)tri::centile({1ms}, 1.5), std::invalid_argument);
    EXPECT_THROW((void)tri::centile({1ms}, std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

TEST(Analyser, MesureLeSejourParPrioriteEtGlobal) {
    const std::vector<Livraison> livraisons{
        une_livraison(1, Priorite::Express, 0ms, 1'000ms),
        une_livraison(2, Priorite::Express, 0ms, 3'000ms),
        une_livraison(3, Priorite::Economique, 500ms, 10'500ms, true),
    };

    const tri::Rapport rapport = tri::analyser(livraisons);

    const auto& express = rapport.par_priorite[static_cast<std::size_t>(Priorite::Express)];
    EXPECT_EQ(express.nombre, 2U);
    EXPECT_EQ(express.moyenne, 2'000ms);
    EXPECT_EQ(express.p95, 3'000ms);
    EXPECT_EQ(express.maximum, 3'000ms);

    const auto& economique = rapport.par_priorite[static_cast<std::size_t>(Priorite::Economique)];
    EXPECT_EQ(economique.nombre, 1U);
    EXPECT_EQ(economique.moyenne, 10'000ms);

    const auto& standard = rapport.par_priorite[static_cast<std::size_t>(Priorite::Standard)];
    EXPECT_EQ(standard.nombre, 0U);

    EXPECT_EQ(rapport.global.nombre, 3U);
    EXPECT_EQ(rapport.global.maximum, 10'000ms);
    EXPECT_EQ(rapport.debordements, 1U);
}

TEST(Analyser, RapportVideSansLivraison) {
    const tri::Rapport rapport = tri::analyser({});

    EXPECT_EQ(rapport.global.nombre, 0U);
    EXPECT_EQ(rapport.debordements, 0U);
}

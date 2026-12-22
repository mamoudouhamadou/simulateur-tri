#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <stdexcept>
#include <vector>

#include "tri/generateur.hpp"

using namespace std::chrono_literals;
using tri::CodeDestination;
using tri::Colis;
using tri::GenerateurColis;
using tri::ParametresGenerateur;
using tri::Priorite;

namespace {

ParametresGenerateur parametres(std::uint64_t graine = 7) {
    return ParametresGenerateur{
        .graine = graine,
        .intervalle_moyen = 200ms,
        .destinations = {CodeDestination::depuis("G1V"), CodeDestination::depuis("H2X"),
                         CodeDestination::depuis("K1A")},
        .repartition_priorites = {30, 60, 10},
        .poids_min_g = 100,
        .poids_max_g = 5'000,
    };
}

}  // namespace

TEST(GenerateurColis, LaMemeGraineProduitLaMemeSuite) {
    GenerateurColis a(parametres(7));
    GenerateurColis b(parametres(7));

    EXPECT_EQ(a.generer(500), b.generer(500));
}

TEST(GenerateurColis, DesGrainesDifferentesProduisentDesSuitesDifferentes) {
    GenerateurColis a(parametres(7));
    GenerateurColis b(parametres(8));

    EXPECT_NE(a.generer(50), b.generer(50));
}

TEST(GenerateurColis, NumeroteEtDateLesColisDansLOrdre) {
    GenerateurColis generateur(parametres());
    const std::vector<Colis> lot = generateur.generer(1'000);

    for (std::size_t i = 0; i < lot.size(); ++i) {
        EXPECT_EQ(lot[i].id().valeur, i + 1);
        if (i > 0) {
            EXPECT_GE(lot[i].arrivee(), lot[i - 1].arrivee());
        }
    }
}

TEST(GenerateurColis, RespecteLesBornesDePoidsEtLesDestinations) {
    const ParametresGenerateur p = parametres();
    GenerateurColis generateur(p);

    for (const Colis& colis : generateur.generer(2'000)) {
        EXPECT_GE(colis.poids_g(), p.poids_min_g);
        EXPECT_LE(colis.poids_g(), p.poids_max_g);
        EXPECT_NE(std::ranges::find(p.destinations, colis.destination()), p.destinations.end());
    }
}

TEST(GenerateurColis, LIntervalleMoyenObserveEstProcheDuParametre) {
    GenerateurColis generateur(parametres());
    constexpr std::size_t nombre = 20'000;
    const std::vector<Colis> lot = generateur.generer(nombre);

    const auto moyenne_ms =
        static_cast<double>(lot.back().arrivee().time_since_epoch().count()) /
        static_cast<double>(nombre);
    // Loi des grands nombres : à 20 000 tirages, l'écart attendu est d'environ 0,7 %.
    EXPECT_NEAR(moyenne_ms, 200.0, 200.0 * 0.03);
}

TEST(GenerateurColis, LaRepartitionDesPrioritesSuitLesPoids) {
    GenerateurColis generateur(parametres());
    constexpr std::size_t nombre = 20'000;

    std::array<std::size_t, 3> comptes{};
    for (const Colis& colis : generateur.generer(nombre)) {
        ++comptes[static_cast<std::size_t>(colis.priorite())];
    }

    const auto proportion = [&](std::size_t i) {
        return static_cast<double>(comptes[i]) / static_cast<double>(nombre);
    };
    EXPECT_NEAR(proportion(0), 0.30, 0.02);
    EXPECT_NEAR(proportion(1), 0.60, 0.02);
    EXPECT_NEAR(proportion(2), 0.10, 0.02);
}

TEST(GenerateurColis, RefuseDesParametresIncoherents) {
    auto sans_destination = parametres();
    sans_destination.destinations.clear();
    EXPECT_THROW(GenerateurColis{sans_destination}, std::invalid_argument);

    auto intervalle_nul = parametres();
    intervalle_nul.intervalle_moyen = 0ms;
    EXPECT_THROW(GenerateurColis{intervalle_nul}, std::invalid_argument);

    auto repartition_nulle = parametres();
    repartition_nulle.repartition_priorites = {0, 0, 0};
    EXPECT_THROW(GenerateurColis{repartition_nulle}, std::invalid_argument);

    auto bornes_inversees = parametres();
    bornes_inversees.poids_min_g = 6'000;
    EXPECT_THROW(GenerateurColis{bornes_inversees}, std::invalid_argument);

    auto trop_lourd = parametres();
    trop_lourd.poids_max_g = Colis::poids_max_g + 1;
    EXPECT_THROW(GenerateurColis{trop_lourd}, std::invalid_argument);
}

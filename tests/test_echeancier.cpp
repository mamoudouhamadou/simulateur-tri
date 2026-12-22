#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <random>
#include <variant>

#include "tri/echeancier.hpp"

using namespace std::chrono_literals;
using tri::Echeancier;
using tri::FinTransit;
using tri::Instant;
using tri::NumeroSortie;

namespace {

// Planifie une FinTransit dont le numéro de sortie sert d'étiquette.
void planifier(Echeancier& echeancier, std::chrono::milliseconds instant, std::uint16_t etiquette) {
    echeancier.planifier(Instant{instant}, FinTransit{NumeroSortie{etiquette}});
}

std::uint16_t etiquette(const tri::Evenement& evenement) {
    return std::get<FinTransit>(evenement.contenu).sortie.valeur;
}

}  // namespace

TEST(Echeancier, EstVideALaCreation) {
    Echeancier echeancier;

    EXPECT_TRUE(echeancier.est_vide());
    EXPECT_EQ(echeancier.taille(), 0U);
    EXPECT_FALSE(echeancier.prochain_instant().has_value());
    EXPECT_FALSE(echeancier.extraire().has_value());
}

TEST(Echeancier, ExtraitDansLOrdreChronologique) {
    Echeancier echeancier;
    planifier(echeancier, 300ms, 3);
    planifier(echeancier, 100ms, 1);
    planifier(echeancier, 200ms, 2);

    EXPECT_EQ(echeancier.prochain_instant(), Instant{100ms});
    EXPECT_EQ(etiquette(*echeancier.extraire()), 1);
    EXPECT_EQ(etiquette(*echeancier.extraire()), 2);
    EXPECT_EQ(etiquette(*echeancier.extraire()), 3);
    EXPECT_TRUE(echeancier.est_vide());
}

TEST(Echeancier, LesEvenementsSimultanesSortentDansLOrdreDePlanification) {
    Echeancier echeancier;
    for (std::uint16_t i = 0; i < 10; ++i) {
        planifier(echeancier, 500ms, i);
    }

    for (std::uint16_t i = 0; i < 10; ++i) {
        EXPECT_EQ(etiquette(*echeancier.extraire()), i);
    }
}

TEST(Echeancier, ResteOrdonneAvecDesInsertionsEntremelees) {
    Echeancier echeancier;
    std::mt19937_64 moteur(42);
    Instant precedent{};

    // Alterne planifications et extractions, comme le fait la simulation :
    // chaque événement extrait est au moins aussi tardif que le précédent.
    for (int tour = 0; tour < 1'000; ++tour) {
        const auto decalage = std::chrono::milliseconds{static_cast<std::int64_t>(moteur() % 1'000)};
        echeancier.planifier(precedent + decalage, tri::FinTraitement{});
        echeancier.planifier(precedent + decalage / 2, tri::FinTraitement{});

        const auto evenement = echeancier.extraire();
        ASSERT_TRUE(evenement.has_value());
        EXPECT_GE(evenement->instant, precedent);
        precedent = evenement->instant;
    }
    EXPECT_EQ(echeancier.taille(), 1'000U);
}

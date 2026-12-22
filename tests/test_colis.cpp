#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <vector>

#include "fabriques.hpp"
#include "tri/colis.hpp"

using namespace std::chrono_literals;
using tri::Colis;
using tri::Priorite;
using tri::test::un_colis;

TEST(Colis, ConserveSesAttributs) {
    const Colis colis = un_colis(42, Priorite::Express, 1'500ms, "H2X", 2'750);

    EXPECT_EQ(colis.id(), tri::IdColis{42});
    EXPECT_EQ(colis.destination().texte(), "H2X");
    EXPECT_EQ(colis.poids_g(), 2'750U);
    EXPECT_EQ(colis.priorite(), Priorite::Express);
    EXPECT_EQ(colis.arrivee(), tri::Instant{1'500ms});
}

TEST(Colis, RefuseUnPoidsNul) {
    EXPECT_THROW((void)un_colis(1, Priorite::Standard, 0ms, "G1V", 0), std::invalid_argument);
}

TEST(Colis, AccepteLePoidsMaximalMaisPasAuDela) {
    EXPECT_NO_THROW((void)un_colis(1, Priorite::Standard, 0ms, "G1V", Colis::poids_max_g));
    EXPECT_THROW((void)un_colis(1, Priorite::Standard, 0ms, "G1V", Colis::poids_max_g + 1),
                 std::invalid_argument);
}

TEST(Colis, RefuseUneArriveeAvantLeDebutDeLaSimulation) {
    EXPECT_THROW((void)un_colis(1, Priorite::Standard, -1ms), std::invalid_argument);
}

TEST(OrdreDeTraitement, LaPrioriteLaPlusHautePasseDAbord) {
    // L'express arrive plus tard, mais passe quand même avant.
    const Colis express = un_colis(1, Priorite::Express, 900ms);
    const Colis standard = un_colis(2, Priorite::Standard, 100ms);

    EXPECT_TRUE(tri::est_plus_urgent(express, standard));
    EXPECT_FALSE(tri::est_plus_urgent(standard, express));
}

TEST(OrdreDeTraitement, APrioriteEgaleLePremierArrivePasseDAbord) {
    const Colis tot = un_colis(9, Priorite::Standard, 100ms);
    const Colis tard = un_colis(1, Priorite::Standard, 200ms);

    EXPECT_TRUE(tri::est_plus_urgent(tot, tard));
    EXPECT_FALSE(tri::est_plus_urgent(tard, tot));
}

TEST(OrdreDeTraitement, LIdentifiantDepartageLesExAequo) {
    const Colis a = un_colis(1, Priorite::Standard, 100ms);
    const Colis b = un_colis(2, Priorite::Standard, 100ms);

    EXPECT_TRUE(tri::est_plus_urgent(a, b));
    EXPECT_FALSE(tri::est_plus_urgent(b, a));
}

TEST(OrdreDeTraitement, EstIrreflexif) {
    const Colis colis = un_colis(1);
    EXPECT_FALSE(tri::est_plus_urgent(colis, colis));
}

TEST(OrdreDeTraitement, PermetDeTrierUnLot) {
    std::vector<Colis> lot{
        un_colis(1, Priorite::Economique, 0ms),
        un_colis(2, Priorite::Standard, 50ms),
        un_colis(3, Priorite::Express, 80ms),
        un_colis(4, Priorite::Standard, 10ms),
        un_colis(5, Priorite::Express, 20ms),
    };

    std::ranges::sort(lot, tri::est_plus_urgent);

    std::vector<std::uint64_t> ordre;
    for (const Colis& colis : lot) {
        ordre.push_back(colis.id().valeur);
    }
    EXPECT_EQ(ordre, (std::vector<std::uint64_t>{5, 3, 4, 2, 1}));
}

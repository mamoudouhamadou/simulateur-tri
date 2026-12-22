#include <gtest/gtest.h>

#include <chrono>
#include <stdexcept>

#include "fabriques.hpp"
#include "tri/convoyeur.hpp"

using namespace std::chrono_literals;
using tri::Convoyeur;
using tri::IdColis;
using tri::test::un_colis;

TEST(Convoyeur, RefuseUneCapaciteNulle) {
    EXPECT_THROW(Convoyeur(0, 500ms), std::invalid_argument);
}

TEST(Convoyeur, RefuseUneDureeDeTransitNulleOuNegative) {
    EXPECT_THROW(Convoyeur(10, 0ms), std::invalid_argument);
    EXPECT_THROW(Convoyeur(10, -5ms), std::invalid_argument);
}

TEST(Convoyeur, EstVideALaCreation) {
    const Convoyeur convoyeur(3, 500ms);

    EXPECT_TRUE(convoyeur.est_vide());
    EXPECT_FALSE(convoyeur.est_plein());
    EXPECT_EQ(convoyeur.taille(), 0U);
    EXPECT_EQ(convoyeur.capacite(), 3U);
    EXPECT_EQ(convoyeur.duree_transit(), 500ms);
    EXPECT_EQ(convoyeur.prochain(), nullptr);
}

TEST(Convoyeur, RestitueLesColisDansLOrdreDArrivee) {
    Convoyeur convoyeur(3, 500ms);
    ASSERT_TRUE(convoyeur.deposer(un_colis(1)));
    ASSERT_TRUE(convoyeur.deposer(un_colis(2)));
    ASSERT_TRUE(convoyeur.deposer(un_colis(3)));

    EXPECT_EQ(convoyeur.retirer()->id(), IdColis{1});
    EXPECT_EQ(convoyeur.retirer()->id(), IdColis{2});
    EXPECT_EQ(convoyeur.retirer()->id(), IdColis{3});
    EXPECT_TRUE(convoyeur.est_vide());
}

TEST(Convoyeur, RefuseUnDepotQuandIlEstPlein) {
    Convoyeur convoyeur(2, 500ms);
    ASSERT_TRUE(convoyeur.deposer(un_colis(1)));
    ASSERT_TRUE(convoyeur.deposer(un_colis(2)));
    ASSERT_TRUE(convoyeur.est_plein());

    EXPECT_FALSE(convoyeur.deposer(un_colis(3)));
    EXPECT_EQ(convoyeur.taille(), 2U);
    EXPECT_EQ(convoyeur.prochain()->id(), IdColis{1});
}

TEST(Convoyeur, AccepteUnNouveauColisApresUnRetrait) {
    Convoyeur convoyeur(1, 500ms);
    ASSERT_TRUE(convoyeur.deposer(un_colis(1)));
    ASSERT_TRUE(convoyeur.retirer().has_value());

    EXPECT_TRUE(convoyeur.deposer(un_colis(2)));
}

TEST(Convoyeur, RetirerSurUnConvoyeurVideNeRetourneRien) {
    Convoyeur convoyeur(1, 500ms);
    EXPECT_FALSE(convoyeur.retirer().has_value());
}

TEST(Convoyeur, ProchainConsulteSansRetirer) {
    Convoyeur convoyeur(2, 500ms);
    ASSERT_TRUE(convoyeur.deposer(un_colis(7)));

    ASSERT_NE(convoyeur.prochain(), nullptr);
    EXPECT_EQ(convoyeur.prochain()->id(), IdColis{7});
    EXPECT_EQ(convoyeur.taille(), 1U);
}

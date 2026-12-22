#include <gtest/gtest.h>

#include <deque>
#include <stdexcept>
#include <string>

#include "tri/tampon_circulaire.hpp"

using tri::TamponCirculaire;

TEST(TamponCirculaire, RefuseUneCapaciteNulle) {
    EXPECT_THROW(TamponCirculaire<int>{0}, std::invalid_argument);
}

TEST(TamponCirculaire, EstVideALaCreation) {
    const TamponCirculaire<int> tampon(4);

    EXPECT_TRUE(tampon.est_vide());
    EXPECT_FALSE(tampon.est_plein());
    EXPECT_EQ(tampon.capacite(), 4U);
    EXPECT_EQ(tampon.tete(), nullptr);
}

TEST(TamponCirculaire, RefuseUnDepotQuandIlEstPlein) {
    TamponCirculaire<int> tampon(2);
    ASSERT_TRUE(tampon.deposer(1));
    ASSERT_TRUE(tampon.deposer(2));

    EXPECT_TRUE(tampon.est_plein());
    EXPECT_FALSE(tampon.deposer(3));
    EXPECT_EQ(*tampon.tete(), 1);
}

TEST(TamponCirculaire, SeComporteCommeUneDequeSurDeNombreuxTours) {
    // Capacité 5, motif de dépôts et de retraits irrégulier : la fin et la
    // tête franchissent la limite du tableau des centaines de fois.
    TamponCirculaire<std::string> tampon(5);
    std::deque<std::string> reference;
    int compteur = 0;

    for (int tour = 0; tour < 1'000; ++tour) {
        const int depots = (tour * 7) % 4;   // 0 à 3 dépôts
        const int retraits = (tour * 5) % 3;  // 0 à 2 retraits
        for (int i = 0; i < depots; ++i) {
            const std::string valeur = std::to_string(compteur++);
            const bool accepte = tampon.deposer(valeur);
            ASSERT_EQ(accepte, reference.size() < 5);
            if (accepte) {
                reference.push_back(valeur);
            }
        }
        for (int i = 0; i < retraits; ++i) {
            const auto retire = tampon.retirer();
            if (reference.empty()) {
                ASSERT_FALSE(retire.has_value());
            } else {
                ASSERT_EQ(retire, reference.front());
                reference.pop_front();
            }
        }
        ASSERT_EQ(tampon.taille(), reference.size());
        if (!reference.empty()) {
            ASSERT_EQ(*tampon.tete(), reference.front());
        }
    }
}

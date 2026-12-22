#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "tri/code_destination.hpp"

using tri::CodeDestination;

TEST(CodeDestination, AccepteUneRtaValide) {
    EXPECT_EQ(CodeDestination::depuis("G1V").texte(), "G1V");
    EXPECT_EQ(CodeDestination::depuis("H3Z").texte(), "H3Z");
}

TEST(CodeDestination, NormaliseEnMajuscules) {
    EXPECT_EQ(CodeDestination::depuis("g1v").texte(), "G1V");
    EXPECT_EQ(CodeDestination::depuis("g1v"), CodeDestination::depuis("G1V"));
}

TEST(CodeDestination, RefuseUneLongueurIncorrecte) {
    EXPECT_THROW((void)CodeDestination::depuis(""), std::invalid_argument);
    EXPECT_THROW((void)CodeDestination::depuis("G1"), std::invalid_argument);
    EXPECT_THROW((void)CodeDestination::depuis("G1V2"), std::invalid_argument);
}

TEST(CodeDestination, RefuseUnFormatAutreQueLettreChiffreLettre) {
    EXPECT_THROW((void)CodeDestination::depuis("11V"), std::invalid_argument);
    EXPECT_THROW((void)CodeDestination::depuis("GAV"), std::invalid_argument);
    EXPECT_THROW((void)CodeDestination::depuis("G12"), std::invalid_argument);
    EXPECT_THROW((void)CodeDestination::depuis("G 1"), std::invalid_argument);
}

TEST(CodeDestination, RefuseLesLettresExcluesParPostesCanada) {
    EXPECT_THROW((void)CodeDestination::depuis("D1V"), std::invalid_argument);  // 1re lettre
    EXPECT_THROW((void)CodeDestination::depuis("W1V"), std::invalid_argument);  // 1re lettre
    EXPECT_THROW((void)CodeDestination::depuis("G1O"), std::invalid_argument);  // 3e lettre
    EXPECT_THROW((void)CodeDestination::depuis("G1U"), std::invalid_argument);  // 3e lettre
}

TEST(CodeDestination, CodesEgauxOntLeMemeHachage) {
    const std::hash<CodeDestination> hacher;
    EXPECT_EQ(hacher(CodeDestination::depuis("G1V")), hacher(CodeDestination::depuis("g1v")));
}

TEST(CodeDestination, CodesDifferentsOntDesClesDifferentes) {
    // L'empaquetage sur 32 bits garantit l'absence de collision de clé.
    EXPECT_NE(CodeDestination::depuis("G1V").cle(), CodeDestination::depuis("G1W").cle());
    EXPECT_NE(CodeDestination::depuis("G1V").cle(), CodeDestination::depuis("H1V").cle());
    EXPECT_NE(CodeDestination::depuis("G1V").cle(), CodeDestination::depuis("G2V").cle());
}

TEST(CodeDestination, LIndiceEstUniqueEtDansLesBornesPourChaqueCodeValide) {
    // Parcourt les 3 600 codes valides : chacun doit avoir son propre indice,
    // inférieur à nombre_indices (condition de la table à adressage direct).
    std::vector<bool> deja_vu(CodeDestination::nombre_indices, false);
    std::size_t nombre = 0;
    for (const char premiere : std::string_view{"ABCEGHJKLMNPRSTVXY"}) {
        for (char chiffre = '0'; chiffre <= '9'; ++chiffre) {
            for (const char troisieme : std::string_view{"ABCEGHJKLMNPRSTVWXYZ"}) {
                const auto code = CodeDestination::depuis(std::string{premiere, chiffre, troisieme});
                const std::size_t indice = code.indice();
                ASSERT_LT(indice, CodeDestination::nombre_indices) << code.texte();
                ASSERT_FALSE(deja_vu[indice]) << code.texte();
                deja_vu[indice] = true;
                ++nombre;
            }
        }
    }
    EXPECT_EQ(nombre, 3'600U);
}

// Vérifie que les structures concurrentes mesurées par les benchmarks se
// comportent exactement comme celles du noyau : une mesure n'a de valeur
// que si les deux structures comparées font le même travail.

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "alternatives.hpp"
#include "fabriques.hpp"
#include "tri/convoyeur.hpp"
#include "tri/echeancier.hpp"
#include "tri/plan_de_tri.hpp"

using namespace std::chrono_literals;
using tri::CodeDestination;
using tri::NumeroSortie;
using tri::test::un_colis;
namespace alt = tri::alternatives;

// ----- Files FIFO bornées -----

template <typename File>
class FileBornee : public testing::Test {};

// La référence (Convoyeur) repose sur un tampon circulaire : comparer celui-ci
// à std::deque sur de nombreux tours vérifie aussi le tampon lui-même.
using FilesBornees = testing::Types<alt::DequeBornee<tri::Colis>, alt::ListeBornee<tri::Colis>>;
TYPED_TEST_SUITE(FileBornee, FilesBornees);

TYPED_TEST(FileBornee, RespecteLOrdreEtLaCapaciteMemeApresPlusieursTours) {
    // Capacité 3, 50 cycles dépôt/retrait : l'indice de fin fait le tour
    // du tableau de nombreuses fois.
    TypeParam file(3);
    tri::Convoyeur reference(3, 1s);
    std::uint64_t prochain_id = 1;

    for (int cycle = 0; cycle < 50; ++cycle) {
        // Remplir jusqu'au refus, comme la référence.
        while (true) {
            const tri::Colis colis = un_colis(prochain_id++);
            const bool accepte = file.deposer(colis);
            ASSERT_EQ(accepte, reference.deposer(colis));
            if (!accepte) {
                break;
            }
        }
        ASSERT_EQ(file.taille(), 3U);
        // Retirer un nombre variable d'éléments (1 à 3).
        for (int i = 0; i <= cycle % 3; ++i) {
            ASSERT_EQ(file.retirer(), reference.retirer());
        }
    }
    while (reference.taille() > 0) {
        ASSERT_EQ(file.retirer(), reference.retirer());
    }
    EXPECT_FALSE(file.retirer().has_value());
}

// ----- Tables d'acheminement -----

template <typename Plan>
class TableAcheminement : public testing::Test {};

using Plans = testing::Types<alt::PlanHachage, alt::PlanArbre, alt::PlanVecteurTrie>;
TYPED_TEST_SUITE(TableAcheminement, Plans);

TYPED_TEST(TableAcheminement, DonneLesMemesSortiesQuePlanDeTri) {
    const NumeroSortie rejet{9};
    TypeParam plan(rejet);
    tri::PlanDeTri reference(10, rejet);

    // Associations dans le désordre, avec une réassociation.
    const std::vector<std::pair<std::string, std::uint16_t>> associations{
        {"H2X", 1}, {"A0A", 2}, {"Y1Z", 3}, {"G1V", 4}, {"M5V", 5}, {"G1V", 6}};
    for (const auto& [texte, sortie] : associations) {
        plan.associer(CodeDestination::depuis(texte), NumeroSortie{sortie});
        reference.associer(CodeDestination::depuis(texte), NumeroSortie{sortie});
    }

    // Codes associés, voisins et extrêmes (premier et dernier code possibles).
    for (const char* texte : {"H2X", "A0A", "Y1Z", "G1V", "M5V", "G1W", "H2A", "Y9Z", "K1A"}) {
        const auto code = CodeDestination::depuis(texte);
        EXPECT_EQ(plan.sortie_pour(code), reference.sortie_pour(code)) << texte;
    }
}

// ----- Échéanciers -----

template <typename E>
class EcheancierConcurrent : public testing::Test {};

using Echeanciers = testing::Types<alt::EcheancierArbre, alt::EcheancierPriorityQueue>;
TYPED_TEST_SUITE(EcheancierConcurrent, Echeanciers);

TYPED_TEST(EcheancierConcurrent, ExtraitDansLeMemeOrdreQueLEcheancier) {
    TypeParam echeancier;
    tri::Echeancier reference;

    // Instants avec beaucoup d'égalités, pour vérifier aussi la séquence.
    for (std::uint16_t i = 0; i < 500; ++i) {
        const tri::Instant instant{std::chrono::milliseconds{(i * 37) % 50}};
        echeancier.planifier(instant, tri::FinTransit{NumeroSortie{i}});
        reference.planifier(instant, tri::FinTransit{NumeroSortie{i}});
    }

    while (auto attendu = reference.extraire()) {
        const auto obtenu = echeancier.extraire();
        ASSERT_TRUE(obtenu.has_value());
        EXPECT_EQ(obtenu->instant, attendu->instant);
        EXPECT_EQ(obtenu->sequence, attendu->sequence);
    }
    EXPECT_FALSE(echeancier.extraire().has_value());
}

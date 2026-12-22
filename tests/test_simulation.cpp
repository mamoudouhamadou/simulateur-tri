#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

#include "fabriques.hpp"
#include "tri/file_entree.hpp"
#include "tri/generateur.hpp"
#include "tri/metriques.hpp"
#include "tri/simulation.hpp"

using namespace std::chrono_literals;
using tri::CodeDestination;
using tri::Convoyeur;
using tri::IdColis;
using tri::Instant;
using tri::NumeroSortie;
using tri::PlanDeTri;
using tri::Priorite;
using tri::Simulation;
using tri::test::un_colis;

namespace {

// Centre de test : G1V → sortie 0, H2X → sortie 1, sortie 2 = rejet.
// Traitement : 100 ms par colis. Transit : 1 s sur chaque convoyeur.
constexpr auto duree_traitement = 100ms;
constexpr auto duree_transit = 1'000ms;

Simulation un_centre(std::size_t capacite_convoyeurs = 10,
                     std::unique_ptr<tri::FileEntree> strategie = std::make_unique<tri::FileFifo>()) {
    PlanDeTri plan(3, NumeroSortie{2});
    plan.associer(CodeDestination::depuis("G1V"), NumeroSortie{0});
    plan.associer(CodeDestination::depuis("H2X"), NumeroSortie{1});
    std::vector<Convoyeur> convoyeurs(3, Convoyeur(capacite_convoyeurs, duree_transit));
    return Simulation(std::move(plan), std::move(convoyeurs), duree_traitement,
                      std::move(strategie));
}

// Conservation : aucun colis n'est créé ni perdu.
void verifier_conservation(const Simulation& simulation) {
    const auto& stats = simulation.statistiques();
    const std::size_t en_traitement = simulation.trieuse_occupee() ? 1 : 0;
    EXPECT_EQ(stats.arrives,
              simulation.en_attente() + en_traitement + simulation.en_transit() + stats.livres);
}

}  // namespace

TEST(Simulation, RefuseUnNombreDeConvoyeursDifferentDuNombreDeSorties) {
    PlanDeTri plan(3, NumeroSortie{2});
    std::vector<Convoyeur> deux(2, Convoyeur(5, duree_transit));

    // Accolades : « Simulation(plan, deux, duree_traitement); » serait lu
    // comme la déclaration de trois variables (« most vexing parse »).
    EXPECT_THROW((Simulation{plan, deux, duree_traitement}), std::invalid_argument);
}

TEST(Simulation, RefuseUneDureeDeTraitementNulle) {
    PlanDeTri plan(1, NumeroSortie{0});
    std::vector<Convoyeur> un(1, Convoyeur(5, duree_transit));

    EXPECT_THROW((Simulation{plan, un, 0ms}), std::invalid_argument);
}

TEST(Simulation, LivreUnColisASaSortieApresTraitementEtTransit) {
    Simulation simulation = un_centre();
    simulation.ajouter_arrivee(un_colis(1, Priorite::Standard, 500ms, "G1V"));

    simulation.executer();

    ASSERT_EQ(simulation.livraisons().size(), 1U);
    const tri::Livraison& livraison = simulation.livraisons().front();
    EXPECT_EQ(livraison.colis, IdColis{1});
    EXPECT_EQ(livraison.sortie, NumeroSortie{0});
    EXPECT_EQ(livraison.arrivee, Instant{500ms});
    EXPECT_EQ(livraison.livraison, Instant{500ms + duree_traitement + duree_transit});
    EXPECT_FALSE(livraison.deborde);
}

TEST(Simulation, EnvoieUnCodeInconnuVersLeRejetSansDebordement) {
    Simulation simulation = un_centre();
    simulation.ajouter_arrivee(un_colis(1, Priorite::Standard, 0ms, "K1A"));

    simulation.executer();

    ASSERT_EQ(simulation.livraisons().size(), 1U);
    EXPECT_EQ(simulation.livraisons().front().sortie, NumeroSortie{2});
    EXPECT_FALSE(simulation.livraisons().front().deborde);
    EXPECT_EQ(simulation.statistiques().debordements, 0U);
}

TEST(Simulation, LaTrieuseTraiteUnColisALaFois) {
    Simulation simulation = un_centre();
    for (std::uint64_t id = 1; id <= 3; ++id) {
        simulation.ajouter_arrivee(un_colis(id, Priorite::Standard, 0ms, "G1V"));
    }

    simulation.executer();

    // Fins de traitement à 100, 200 et 300 ms, puis 1 s de transit.
    ASSERT_EQ(simulation.livraisons().size(), 3U);
    EXPECT_EQ(simulation.livraisons()[0].livraison, Instant{1'100ms});
    EXPECT_EQ(simulation.livraisons()[1].livraison, Instant{1'200ms});
    EXPECT_EQ(simulation.livraisons()[2].livraison, Instant{1'300ms});
}

TEST(Simulation, LaFileDEntreeRespecteLOrdreDArrivee) {
    // File d'entrée FIFO : un express arrivé après un économique attend son tour.
    // (Les stratégies par priorité sont comparées séparément.)
    Simulation simulation = un_centre();
    simulation.ajouter_arrivee(un_colis(1, Priorite::Economique, 0ms, "G1V"));
    simulation.ajouter_arrivee(un_colis(2, Priorite::Economique, 10ms, "G1V"));
    simulation.ajouter_arrivee(un_colis(3, Priorite::Express, 20ms, "G1V"));

    simulation.executer();

    ASSERT_EQ(simulation.livraisons().size(), 3U);
    EXPECT_EQ(simulation.livraisons()[0].colis, IdColis{1});
    EXPECT_EQ(simulation.livraisons()[1].colis, IdColis{2});
    EXPECT_EQ(simulation.livraisons()[2].colis, IdColis{3});
}

TEST(Simulation, UnConvoyeurPleinFaitDeborderVersLeRejet) {
    Simulation simulation = un_centre(1);
    simulation.ajouter_arrivee(un_colis(1, Priorite::Standard, 0ms, "G1V"));
    simulation.ajouter_arrivee(un_colis(2, Priorite::Standard, 0ms, "G1V"));

    simulation.executer();

    // Le colis 1 occupe le convoyeur de 100 à 1 100 ms ; le colis 2, trié
    // à 200 ms, trouve le convoyeur plein et déborde aussitôt.
    ASSERT_EQ(simulation.livraisons().size(), 2U);
    const tri::Livraison& deborde = simulation.livraisons()[0];
    EXPECT_EQ(deborde.colis, IdColis{2});
    EXPECT_EQ(deborde.sortie, NumeroSortie{2});
    EXPECT_EQ(deborde.livraison, Instant{200ms});
    EXPECT_TRUE(deborde.deborde);
    EXPECT_EQ(simulation.livraisons()[1].colis, IdColis{1});
    EXPECT_EQ(simulation.statistiques().debordements, 1U);
}

TEST(Simulation, ExecuterJusquaSArreteALaLimite) {
    Simulation simulation = un_centre();
    simulation.ajouter_arrivee(un_colis(1, Priorite::Standard, 0ms, "G1V"));

    simulation.executer_jusqua(Instant{500ms});

    EXPECT_EQ(simulation.maintenant(), Instant{500ms});
    EXPECT_EQ(simulation.en_transit(), 1U);
    EXPECT_TRUE(simulation.livraisons().empty());

    simulation.executer();
    EXPECT_EQ(simulation.livraisons().size(), 1U);
}

TEST(Simulation, RefuseUneArriveeDansLePasse) {
    Simulation simulation = un_centre();
    simulation.executer_jusqua(Instant{1'000ms});

    EXPECT_THROW(simulation.ajouter_arrivee(un_colis(1, Priorite::Standard, 999ms)),
                 std::invalid_argument);
}

TEST(Simulation, ConserveLesColisAChaquePasSousForteCharge) {
    // 2 000 colis toutes les 80 ms en moyenne, pour 100 ms de traitement :
    // la trieuse est saturée et la file d'entrée grossit.
    Simulation simulation = un_centre(3);
    tri::GenerateurColis generateur({
        .graine = 2026,
        .intervalle_moyen = 80ms,
        .destinations = {CodeDestination::depuis("G1V"), CodeDestination::depuis("H2X"),
                         CodeDestination::depuis("K1A")},
    });
    for (const tri::Colis& colis : generateur.generer(2'000)) {
        simulation.ajouter_arrivee(colis);
    }

    Instant precedent{};
    while (simulation.executer_un_pas()) {
        verifier_conservation(simulation);
        ASSERT_GE(simulation.maintenant(), precedent);  // le temps ne recule jamais
        precedent = simulation.maintenant();
    }

    EXPECT_EQ(simulation.statistiques().arrives, 2'000U);
    EXPECT_EQ(simulation.statistiques().livres, 2'000U);
    EXPECT_EQ(simulation.en_attente(), 0U);
    EXPECT_EQ(simulation.en_transit(), 0U);
    EXPECT_FALSE(simulation.trieuse_occupee());
}

TEST(Simulation, EstDeterministe) {
    auto executer = [] {
        Simulation simulation = un_centre(2);
        tri::GenerateurColis generateur({
            .graine = 99,
            .intervalle_moyen = 120ms,
            .destinations = {CodeDestination::depuis("G1V"), CodeDestination::depuis("H2X")},
        });
        for (const tri::Colis& colis : generateur.generer(1'000)) {
            simulation.ajouter_arrivee(colis);
        }
        simulation.executer();
        return simulation.livraisons();
    };

    EXPECT_EQ(executer(), executer());
}

TEST(Simulation, RefuseUneFileDEntreeAbsente) {
    PlanDeTri plan(1, NumeroSortie{0});
    std::vector<Convoyeur> un(1, Convoyeur(5, duree_transit));

    EXPECT_THROW((Simulation{plan, un, duree_traitement, nullptr}), std::invalid_argument);
}

TEST(Simulation, IndiqueSaStrategie) {
    EXPECT_EQ(un_centre().strategie(), "fifo");
    EXPECT_EQ(un_centre(10, std::make_unique<tri::FilePrioritaire>()).strategie(), "priorite");
}

TEST(Simulation, AvecLaPrioriteStricteUnExpressDoubleLesEconomiquesEnAttente) {
    Simulation simulation = un_centre(10, std::make_unique<tri::FilePrioritaire>());
    simulation.ajouter_arrivee(un_colis(1, Priorite::Economique, 0ms, "G1V"));
    simulation.ajouter_arrivee(un_colis(2, Priorite::Economique, 10ms, "G1V"));
    simulation.ajouter_arrivee(un_colis(3, Priorite::Express, 20ms, "G1V"));

    simulation.executer();

    // Le colis 1 est pris dès son arrivée (trieuse libre). À 100 ms, la file
    // contient 2 (économique) et 3 (express) : l'express passe d'abord.
    ASSERT_EQ(simulation.livraisons().size(), 3U);
    EXPECT_EQ(simulation.livraisons()[0].colis, IdColis{1});
    EXPECT_EQ(simulation.livraisons()[1].colis, IdColis{3});
    EXPECT_EQ(simulation.livraisons()[2].colis, IdColis{2});
}

namespace {

// Centre surchargé (une arrivée toutes les 90 ms pour 100 ms de traitement),
// alimenté par le même flux quelle que soit la stratégie.
tri::Rapport mesurer_en_surcharge(std::unique_ptr<tri::FileEntree> strategie) {
    Simulation simulation = un_centre(50, std::move(strategie));
    tri::GenerateurColis generateur({
        .graine = 314,
        .intervalle_moyen = 90ms,
        .destinations = {CodeDestination::depuis("G1V"), CodeDestination::depuis("H2X")},
    });
    for (const tri::Colis& colis : generateur.generer(3'000)) {
        simulation.ajouter_arrivee(colis);
    }
    simulation.executer();
    return tri::analyser(simulation.livraisons());
}

const tri::MesuresSejour& mesures(const tri::Rapport& rapport, Priorite priorite) {
    return rapport.par_priorite[static_cast<std::size_t>(priorite)];
}

}  // namespace

TEST(Strategies, LaPrioriteStricteAccelereLesExpressParRapportALaFifo) {
    const tri::Rapport fifo = mesurer_en_surcharge(std::make_unique<tri::FileFifo>());
    const tri::Rapport stricte = mesurer_en_surcharge(std::make_unique<tri::FilePrioritaire>());

    EXPECT_LT(mesures(stricte, Priorite::Express).moyenne,
              mesures(fifo, Priorite::Express).moyenne);
    // Tous les colis sont livrés dans les deux cas : seul l'ordre change.
    EXPECT_EQ(fifo.global.nombre, stricte.global.nombre);
}

TEST(Strategies, LeVieillissementLimiteLaFamineDesEconomiques) {
    const tri::Rapport stricte = mesurer_en_surcharge(std::make_unique<tri::FilePrioritaire>());
    const tri::Rapport vieillissement =
        mesurer_en_surcharge(std::make_unique<tri::FileAvecVieillissement>(5s));

    EXPECT_LT(mesures(vieillissement, Priorite::Economique).maximum,
              mesures(stricte, Priorite::Economique).maximum);
    // En contrepartie, les express attendent un peu plus qu'en priorité stricte.
    EXPECT_GE(mesures(vieillissement, Priorite::Express).moyenne,
              mesures(stricte, Priorite::Express).moyenne);
}

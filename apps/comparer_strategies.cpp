// Compare les stratégies de file d'entrée sur un même flux de colis.
//
// Pour chaque niveau de charge, le même générateur (même graine) produit
// exactement les mêmes colis : seules les stratégies diffèrent, la
// comparaison est donc équitable.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

#include "tri/convoyeur.hpp"
#include "tri/file_entree.hpp"
#include "tri/generateur.hpp"
#include "tri/metriques.hpp"
#include "tri/plan_de_tri.hpp"
#include "tri/priorite.hpp"
#include "tri/simulation.hpp"

namespace {

using namespace std::chrono_literals;
using tri::CodeDestination;

// Paramètres du centre simulé.
constexpr std::size_t nombre_colis = 20'000;
constexpr std::uint64_t graine = 2026;
constexpr auto duree_traitement = 500ms;  // trieuse : 7 200 colis par heure au maximum
constexpr auto duree_transit = 20s;
constexpr std::size_t capacite_convoyeur = 12;
constexpr auto pas_vieillissement = 30s;

// Destinations desservies : une sortie chacune. La dernière sortie est le rejet.
constexpr std::array<std::string_view, 7> codes_desservis{"G1V", "G1K", "G2B", "H2X",
                                                          "H3Z", "J4K", "K1A"};

tri::Simulation construire_centre(std::unique_ptr<tri::FileEntree> strategie) {
    const auto rejet = static_cast<std::uint16_t>(codes_desservis.size());
    tri::PlanDeTri plan(static_cast<std::uint16_t>(rejet + 1), tri::NumeroSortie{rejet});
    for (std::uint16_t i = 0; i < rejet; ++i) {
        plan.associer(CodeDestination::depuis(codes_desservis[i]), tri::NumeroSortie{i});
    }
    std::vector<tri::Convoyeur> convoyeurs(plan.nombre_sorties(),
                                           tri::Convoyeur(capacite_convoyeur, duree_transit));
    return tri::Simulation(std::move(plan), std::move(convoyeurs), duree_traitement,
                           std::move(strategie));
}

std::vector<tri::Colis> generer_flux(tri::Duree intervalle_moyen) {
    tri::ParametresGenerateur parametres{
        .graine = graine, .intervalle_moyen = intervalle_moyen, .destinations = {}};
    for (std::string_view code : codes_desservis) {
        parametres.destinations.push_back(CodeDestination::depuis(code));
    }
    // Une destination non desservie : ces colis partent au rejet.
    parametres.destinations.push_back(CodeDestination::depuis("M5V"));
    return tri::GenerateurColis(parametres).generer(nombre_colis);
}

double en_secondes(tri::Duree duree) {
    return std::chrono::duration<double>(duree).count();
}

void afficher(std::string_view strategie, const tri::Rapport& rapport) {
    constexpr std::array priorites{tri::Priorite::Express, tri::Priorite::Standard,
                                   tri::Priorite::Economique};
    for (const tri::Priorite priorite : priorites) {
        const tri::MesuresSejour& m = rapport.par_priorite[static_cast<std::size_t>(priorite)];
        std::cout << std::format("  {:<15} {:<11} {:>7} {:>11.1f} {:>9.1f} {:>9.1f}\n", strategie,
                                 tri::nom(priorite), m.nombre, en_secondes(m.moyenne),
                                 en_secondes(m.p95), en_secondes(m.maximum));
        strategie = "";
    }
    std::cout << std::format("  {:<15} {:<11} {:>7} {:>11.1f} {:>9.1f} {:>9.1f}   debordements : {}\n",
                             "", "(tous)", rapport.global.nombre,
                             en_secondes(rapport.global.moyenne), en_secondes(rapport.global.p95),
                             en_secondes(rapport.global.maximum), rapport.debordements);
}

}  // namespace

int main() {
    using Fabrique = std::function<std::unique_ptr<tri::FileEntree>()>;
    const std::vector<Fabrique> strategies{
        [] { return std::make_unique<tri::FileFifo>(); },
        [] { return std::make_unique<tri::FilePrioritaire>(); },
        [] { return std::make_unique<tri::FileAvecVieillissement>(pas_vieillissement); },
    };

    // Charge = durée de traitement / intervalle moyen entre deux arrivées.
    // Au-delà de 100 %, la file d'entrée grossit sans limite.
    const std::vector<tri::Duree> intervalles{625ms, 526ms, 455ms};

    std::cout << std::format("{} colis, graine {}, traitement {} ms, transit {} s, "
                             "vieillissement d'un niveau par {} s\n",
                             nombre_colis, graine, duree_traitement.count(),
                             duree_transit.count(), pas_vieillissement.count());

    for (const tri::Duree intervalle : intervalles) {
        const double charge = en_secondes(duree_traitement) / en_secondes(intervalle);
        std::cout << std::format("\nCharge {:.0f} % (une arrivee toutes les {} ms en moyenne)\n",
                                 charge * 100.0, intervalle.count());
        std::cout << std::format("  {:<15} {:<11} {:>7} {:>11} {:>9} {:>9}\n", "strategie",
                                 "priorite", "colis", "moyenne (s)", "p95 (s)", "max (s)");

        const std::vector<tri::Colis> flux = generer_flux(intervalle);
        for (const Fabrique& fabrique : strategies) {
            tri::Simulation simulation = construire_centre(fabrique());
            for (const tri::Colis& colis : flux) {
                simulation.ajouter_arrivee(colis);
            }
            simulation.executer();
            afficher(simulation.strategie(), tri::analyser(simulation.livraisons()));
        }
    }
    return 0;
}

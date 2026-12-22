#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#include "tri/code_destination.hpp"
#include "tri/colis.hpp"
#include "tri/temps.hpp"

namespace tri {

struct ParametresGenerateur {
    std::uint64_t graine = 1;
    // Temps moyen entre deux arrivées (processus de Poisson).
    Duree intervalle_moyen{1'000};
    // Destinations tirées uniformément.
    std::vector<CodeDestination> destinations;
    // Poids relatifs des priorités, dans l'ordre Economique, Standard, Express.
    std::array<std::uint32_t, 3> repartition_priorites{30, 60, 10};
    std::uint32_t poids_min_g = 100;
    std::uint32_t poids_max_g = 20'000;
};

// Génère un flux de colis pseudo-aléatoire et reproductible : la même graine
// produit exactement la même suite de colis, sur toute plateforme.
//
// Le moteur std::mt19937_64 est entièrement spécifié par la norme : sa suite
// de nombres est identique avec GCC, Clang et MSVC. En revanche, les
// distributions (std::uniform_int_distribution, std::exponential_distribution…)
// ont un algorithme laissé libre à chaque bibliothèque standard : elles sont
// donc réécrites ici pour garantir des résultats identiques en CI Linux
// et Windows.
class GenerateurColis {
public:
    // Lance std::invalid_argument si les paramètres sont incohérents.
    explicit GenerateurColis(ParametresGenerateur parametres);

    // Colis suivant : identifiants croissants à partir de 1, instants
    // d'arrivée croissants (au sens large).
    [[nodiscard]] Colis suivant();

    [[nodiscard]] std::vector<Colis> generer(std::size_t nombre);

private:
    // Entier uniforme dans [0, borne), sans biais (méthode du rejet).
    [[nodiscard]] std::uint64_t entier_inferieur_a(std::uint64_t borne);
    // Réel uniforme dans [0, 1), à partir de 53 bits aléatoires.
    [[nodiscard]] double reel_unitaire();

    [[nodiscard]] Duree intervalle_exponentiel();
    [[nodiscard]] Priorite priorite_aleatoire();

    ParametresGenerateur parametres_;
    std::uint64_t total_repartition_;
    std::mt19937_64 moteur_;
    std::uint64_t prochain_id_ = 1;
    Instant instant_{};
};

}  // namespace tri

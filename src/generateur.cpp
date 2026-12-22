#include "tri/generateur.hpp"

#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace tri {

GenerateurColis::GenerateurColis(ParametresGenerateur parametres)
    : parametres_(std::move(parametres)),
      total_repartition_(std::accumulate(parametres_.repartition_priorites.begin(),
                                         parametres_.repartition_priorites.end(),
                                         std::uint64_t{0})),
      moteur_(parametres_.graine) {
    if (parametres_.destinations.empty()) {
        throw std::invalid_argument("le generateur exige au moins une destination");
    }
    if (parametres_.intervalle_moyen <= Duree::zero()) {
        throw std::invalid_argument("l'intervalle moyen doit etre strictement positif");
    }
    if (total_repartition_ == 0) {
        throw std::invalid_argument("la repartition des priorites ne peut pas etre nulle");
    }
    if (parametres_.poids_min_g == 0 || parametres_.poids_min_g > parametres_.poids_max_g ||
        parametres_.poids_max_g > Colis::poids_max_g) {
        throw std::invalid_argument("bornes de poids invalides");
    }
}

Colis GenerateurColis::suivant() {
    instant_ += intervalle_exponentiel();

    const auto& destinations = parametres_.destinations;
    const CodeDestination destination =
        destinations[static_cast<std::size_t>(entier_inferieur_a(destinations.size()))];

    const std::uint64_t etendue =
        std::uint64_t{parametres_.poids_max_g} - parametres_.poids_min_g + 1;
    const auto poids_g =
        static_cast<std::uint32_t>(parametres_.poids_min_g + entier_inferieur_a(etendue));

    const Priorite priorite = priorite_aleatoire();
    return Colis{IdColis{prochain_id_++}, destination, poids_g, priorite, instant_};
}

std::vector<Colis> GenerateurColis::generer(std::size_t nombre) {
    std::vector<Colis> lot;
    lot.reserve(nombre);  // une seule allocation
    for (std::size_t i = 0; i < nombre; ++i) {
        lot.push_back(suivant());
    }
    return lot;
}

std::uint64_t GenerateurColis::entier_inferieur_a(std::uint64_t borne) {
    // Un simple « x % borne » favorise les petites valeurs quand 2^64 n'est
    // pas un multiple de borne. On rejette donc les tirages de la dernière
    // tranche incomplète : chaque résultat reste équiprobable.
    constexpr std::uint64_t maximum = std::numeric_limits<std::uint64_t>::max();
    const std::uint64_t limite = maximum - (maximum % borne);
    std::uint64_t tirage = moteur_();
    while (tirage >= limite) {
        tirage = moteur_();
    }
    return tirage % borne;
}

double GenerateurColis::reel_unitaire() {
    // Un double a 53 bits de mantisse : on garde les 53 bits de poids fort
    // et on les divise par 2^53, ce qui donne un réel exact dans [0, 1).
    return static_cast<double>(moteur_() >> 11U) * 0x1.0p-53;
}

Duree GenerateurColis::intervalle_exponentiel() {
    // Méthode de l'inverse : si U est uniforme sur [0, 1), alors
    // -moyenne × ln(1 - U) suit une loi exponentielle de cette moyenne.
    // Des intervalles exponentiels donnent un processus d'arrivées de Poisson,
    // le modèle classique d'arrivées indépendantes.
    const double moyenne = static_cast<double>(parametres_.intervalle_moyen.count());
    const double tirage = -moyenne * std::log1p(-reel_unitaire());
    return Duree{static_cast<Duree::rep>(std::llround(tirage))};
}

Priorite GenerateurColis::priorite_aleatoire() {
    // Tirage pondéré : on tire un entier dans [0, total), puis on cherche
    // dans quelle tranche cumulée il tombe.
    std::uint64_t tirage = entier_inferieur_a(total_repartition_);
    const auto& repartition = parametres_.repartition_priorites;
    for (std::size_t i = 0; i < repartition.size(); ++i) {
        if (tirage < repartition[i]) {
            return static_cast<Priorite>(i);
        }
        tirage -= repartition[i];
    }
    return Priorite::Standard;  // inatteignable : tirage < total
}

}  // namespace tri

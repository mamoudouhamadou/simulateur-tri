#include "tri/colis.hpp"

#include <stdexcept>
#include <string>

namespace tri {

Colis::Colis(IdColis id, CodeDestination destination, std::uint32_t poids_g,
             Priorite priorite, Instant arrivee)
    : id_(id),
      destination_(destination),
      poids_g_(poids_g),
      priorite_(priorite),
      arrivee_(arrivee) {
    if (poids_g_ == 0 || poids_g_ > poids_max_g) {
        throw std::invalid_argument("poids de colis invalide : " + std::to_string(poids_g_) +
                                    " g (attendu : de 1 a " + std::to_string(poids_max_g) +
                                    " g)");
    }
    if (arrivee_ < Instant{}) {
        throw std::invalid_argument("instant d'arrivee anterieur au debut de la simulation");
    }
}

bool est_plus_urgent(const Colis& a, const Colis& b) noexcept {
    if (a.priorite() != b.priorite()) {
        return a.priorite() > b.priorite();
    }
    if (a.arrivee() != b.arrivee()) {
        return a.arrivee() < b.arrivee();
    }
    return a.id() < b.id();
}

}  // namespace tri

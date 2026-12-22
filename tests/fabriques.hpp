#pragma once

#include <chrono>
#include <cstdint>
#include <string_view>

#include "tri/colis.hpp"

namespace tri::test {

// Fabrique de colis valides pour les tests : seuls les attributs utiles
// au test sont précisés, les autres prennent une valeur par défaut.
inline Colis un_colis(std::uint64_t id, Priorite priorite = Priorite::Standard,
                      std::chrono::milliseconds arrivee = std::chrono::milliseconds{0},
                      std::string_view destination = "G1V", std::uint32_t poids_g = 1'000) {
    return Colis{IdColis{id}, CodeDestination::depuis(destination), poids_g, priorite,
                 Instant{arrivee}};
}

}  // namespace tri::test

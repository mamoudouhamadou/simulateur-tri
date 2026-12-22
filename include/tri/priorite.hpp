#pragma once

#include <cstdint>
#include <string_view>

namespace tri {

// Niveau de service d'un colis. La valeur sous-jacente définit l'ordre :
// plus elle est grande, plus le colis est urgent. Une enum class empêche
// toute conversion implicite vers un entier.
enum class Priorite : std::uint8_t {
    Economique = 0,
    Standard = 1,
    Express = 2,
};

[[nodiscard]] constexpr std::string_view nom(Priorite priorite) noexcept {
    switch (priorite) {
        case Priorite::Economique: return "economique";
        case Priorite::Standard: return "standard";
        case Priorite::Express: return "express";
    }
    return "inconnue";
}

}  // namespace tri

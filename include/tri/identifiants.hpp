#pragma once

#include <compare>
#include <cstdint>

namespace tri {

// Types forts : un identifiant de colis et un numéro de sortie ne sont pas
// interchangeables, même s'ils sont tous deux des entiers. Passer l'un à la
// place de l'autre devient une erreur de compilation, sans coût à l'exécution.

struct IdColis {
    std::uint64_t valeur{};

    // Comparaisons (==, !=, <, <=, >, >=) générées par le compilateur.
    friend constexpr auto operator<=>(const IdColis&, const IdColis&) = default;
};

struct NumeroSortie {
    std::uint16_t valeur{};

    friend constexpr auto operator<=>(const NumeroSortie&, const NumeroSortie&) = default;
};

}  // namespace tri

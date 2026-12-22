#pragma once

#include <cstdint>
#include <variant>

#include "tri/colis.hpp"
#include "tri/identifiants.hpp"
#include "tri/temps.hpp"

namespace tri {

// Les trois événements qui font évoluer le centre de tri.

// Un colis arrive à l'entrée du centre et rejoint la file d'attente.
struct ArriveeColis {
    Colis colis;
};

// La trieuse a fini de lire l'étiquette du colis en cours : le colis est
// dirigé vers le convoyeur de sa sortie.
struct FinTraitement {};

// Le colis en tête du convoyeur de cette sortie atteint sa goulotte.
struct FinTransit {
    NumeroSortie sortie;
};

// std::variant : un type somme (« l'un de ces trois types »), sans
// allocation dynamique ni hiérarchie de classes virtuelles. std::visit
// choisit le bon traitement, et le compilateur signale un type oublié.
using ContenuEvenement = std::variant<ArriveeColis, FinTraitement, FinTransit>;

struct Evenement {
    Instant instant;
    // Numéro d'ordre de planification : départage deux événements simultanés
    // (le premier planifié est traité en premier), ce qui rend l'ordre total.
    std::uint64_t sequence;
    ContenuEvenement contenu;
};

}  // namespace tri

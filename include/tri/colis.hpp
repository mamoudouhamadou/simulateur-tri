#pragma once

#include <cstdint>

#include "tri/code_destination.hpp"
#include "tri/identifiants.hpp"
#include "tri/priorite.hpp"
#include "tri/temps.hpp"

namespace tri {

// Un colis entrant dans le centre de tri. Objet-valeur immuable : ses
// attributs sont fixés à la construction, qui valide les règles du domaine.
class Colis {
public:
    // Poids maximal accepté par les convoyeurs, en grammes.
    static constexpr std::uint32_t poids_max_g = 30'000;

    // Lance std::invalid_argument si le poids est nul ou dépasse poids_max_g,
    // ou si l'instant d'arrivée précède le début de la simulation.
    Colis(IdColis id, CodeDestination destination, std::uint32_t poids_g,
          Priorite priorite, Instant arrivee);

    [[nodiscard]] IdColis id() const noexcept { return id_; }
    [[nodiscard]] const CodeDestination& destination() const noexcept { return destination_; }
    [[nodiscard]] std::uint32_t poids_g() const noexcept { return poids_g_; }
    [[nodiscard]] Priorite priorite() const noexcept { return priorite_; }
    [[nodiscard]] Instant arrivee() const noexcept { return arrivee_; }

    friend bool operator==(const Colis&, const Colis&) = default;

private:
    // Le poids est un entier de grammes, et non un double en kilogrammes :
    // pas d'erreur d'arrondi, et les comparaisons sont exactes.
    IdColis id_;
    CodeDestination destination_;
    std::uint32_t poids_g_;
    Priorite priorite_;
    Instant arrivee_;
};

// Ordre de traitement : vrai si « a » doit passer avant « b ».
//   1. la priorité la plus haute d'abord ;
//   2. à priorité égale, le colis arrivé le plus tôt (premier arrivé, premier servi) ;
//   3. en dernier recours, le plus petit identifiant.
// Le troisième critère rend l'ordre total : deux colis distincts ne sont
// jamais « équivalents », ce qui rend la simulation déterministe.
// C'est un ordre strict (irréflexif, transitif), utilisable par std::sort
// et par une file de priorité.
[[nodiscard]] bool est_plus_urgent(const Colis& a, const Colis& b) noexcept;

}  // namespace tri

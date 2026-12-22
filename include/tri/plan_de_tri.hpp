#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "tri/code_destination.hpp"
#include "tri/identifiants.hpp"

namespace tri {

// Table d'acheminement : associe chaque code de destination à une sortie
// (goulotte) du centre de tri. Un code inconnu est envoyé vers la sortie
// de rejet, où les colis sont traités manuellement.
//
// Structure : une table à adressage direct. Chaque code possible a sa case,
// à l'indice CodeDestination::indice() (6 760 cases de 2 octets, 13,5 Kio).
//   - recherche : O(1) dans le pire cas, sans hachage ni collision ;
//   - la table tient dans le cache du processeur.
// Mesurée 8 à 17 fois plus rapide que std::unordered_map (structure initiale
// du projet). Contrepartie : elle dépend du format des codes, et sa taille
// est fixe même si peu de codes sont associés.
class PlanDeTri {
public:
    // Lance std::invalid_argument si nombre_sorties est nul ou si la sortie
    // de rejet n'existe pas.
    PlanDeTri(std::uint16_t nombre_sorties, NumeroSortie sortie_rejet);

    // Associe un code à une sortie ; remplace une association existante.
    // Lance std::out_of_range si la sortie n'existe pas.
    void associer(const CodeDestination& code, NumeroSortie sortie);

    // Sortie d'un code, ou la sortie de rejet si le code est inconnu.
    [[nodiscard]] NumeroSortie sortie_pour(const CodeDestination& code) const noexcept {
        const std::uint16_t valeur = table_[code.indice()];
        return valeur == absent ? sortie_rejet_ : NumeroSortie{valeur};
    }

    [[nodiscard]] bool connait(const CodeDestination& code) const noexcept {
        return table_[code.indice()] != absent;
    }

    [[nodiscard]] std::uint16_t nombre_sorties() const noexcept { return nombre_sorties_; }
    [[nodiscard]] NumeroSortie sortie_rejet() const noexcept { return sortie_rejet_; }
    [[nodiscard]] std::size_t nombre_associations() const noexcept { return nombre_associations_; }

private:
    // Valeur sentinelle « aucune association ». Jamais un numéro de sortie
    // valide : le constructeur refuse 65 535 sorties ou plus.
    static constexpr std::uint16_t absent = 0xFFFF;

    std::uint16_t nombre_sorties_;
    NumeroSortie sortie_rejet_;
    std::size_t nombre_associations_ = 0;
    std::array<std::uint16_t, CodeDestination::nombre_indices> table_{};
};

}  // namespace tri

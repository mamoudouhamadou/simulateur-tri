#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "tri/code_destination.hpp"
#include "tri/identifiants.hpp"

namespace tri {

// Table d'acheminement : associe chaque code de destination à une sortie
// (goulotte) du centre de tri. Un code inconnu est envoyé vers la sortie
// de rejet, où les colis sont traités manuellement.
//
// Structure : std::unordered_map (table de hachage). La recherche se fait
// en O(1) en moyenne, une opération exécutée pour chaque colis trié.
// Un std::map (arbre équilibré) donnerait O(log n) et un ordre de parcours,
// dont le tri n'a pas besoin.
class PlanDeTri {
public:
    // Lance std::invalid_argument si nombre_sorties est nul ou si la sortie
    // de rejet n'existe pas.
    PlanDeTri(std::uint16_t nombre_sorties, NumeroSortie sortie_rejet);

    // Associe un code à une sortie ; remplace une association existante.
    // Lance std::out_of_range si la sortie n'existe pas.
    void associer(const CodeDestination& code, NumeroSortie sortie);

    // Sortie d'un code, ou la sortie de rejet si le code est inconnu.
    [[nodiscard]] NumeroSortie sortie_pour(const CodeDestination& code) const;

    [[nodiscard]] bool connait(const CodeDestination& code) const;

    [[nodiscard]] std::uint16_t nombre_sorties() const noexcept { return nombre_sorties_; }
    [[nodiscard]] NumeroSortie sortie_rejet() const noexcept { return sortie_rejet_; }
    [[nodiscard]] std::size_t nombre_associations() const noexcept { return table_.size(); }

private:
    std::uint16_t nombre_sorties_;
    NumeroSortie sortie_rejet_;
    std::unordered_map<CodeDestination, NumeroSortie> table_;
};

}  // namespace tri

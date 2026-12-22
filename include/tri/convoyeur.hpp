#pragma once

#include <cstddef>
#include <deque>
#include <optional>

#include "tri/colis.hpp"
#include "tri/temps.hpp"

namespace tri {

// Tronçon de convoyeur : une file FIFO de capacité bornée.
// Les colis sortent dans l'ordre où ils sont entrés.
//
// Structure : std::deque. Ajout en fin et retrait en tête en O(1),
// sans décaler les éléments (contrairement au retrait en tête d'un
// std::vector, en O(n)). Une file circulaire sur un tableau fixe est une
// alternative qui sera mesurée à l'étape des benchmarks.
class Convoyeur {
public:
    // Lance std::invalid_argument si la capacité est nulle ou si la durée
    // de transit n'est pas strictement positive.
    Convoyeur(std::size_t capacite, Duree duree_transit);

    // Ajoute un colis en fin de file. Retourne false, sans rien modifier,
    // si le convoyeur est plein : c'est à l'appelant de décider quoi faire
    // (attendre, dévier le colis). [[nodiscard]] oblige à traiter ce cas.
    [[nodiscard]] bool deposer(const Colis& colis);

    // Retire le colis en tête de file, ou std::nullopt si la file est vide.
    [[nodiscard]] std::optional<Colis> retirer();

    // Consulte le colis en tête sans le retirer (nullptr si vide).
    // Le pointeur est invalidé par le prochain deposer() ou retirer().
    [[nodiscard]] const Colis* prochain() const noexcept;

    [[nodiscard]] std::size_t taille() const noexcept { return file_.size(); }
    [[nodiscard]] std::size_t capacite() const noexcept { return capacite_; }
    [[nodiscard]] bool est_vide() const noexcept { return file_.empty(); }
    [[nodiscard]] bool est_plein() const noexcept { return file_.size() >= capacite_; }
    [[nodiscard]] Duree duree_transit() const noexcept { return duree_transit_; }

private:
    std::size_t capacite_;
    Duree duree_transit_;
    std::deque<Colis> file_;
};

}  // namespace tri

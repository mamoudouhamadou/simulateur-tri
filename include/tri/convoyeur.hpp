#pragma once

#include <cstddef>
#include <optional>

#include "tri/colis.hpp"
#include "tri/tampon_circulaire.hpp"
#include "tri/temps.hpp"

namespace tri {

// Tronçon de convoyeur : une file FIFO de capacité bornée.
// Les colis sortent dans l'ordre où ils sont entrés.
//
// Structure : un tampon circulaire. La capacité d'un convoyeur est fixe,
// ce qui permet d'allouer toute la mémoire une fois pour toutes. Dépôt,
// retrait et consultation en O(1). Mesuré 1,3 à 2,2 fois plus rapide que
// std::deque (structure initiale du projet), et 5 à 8 fois plus rapide
// qu'une liste chaînée.
class Convoyeur {
public:
    // Lance std::invalid_argument si la capacité est nulle ou si la durée
    // de transit n'est pas strictement positive.
    Convoyeur(std::size_t capacite, Duree duree_transit);

    // Ajoute un colis en fin de file. Retourne false, sans rien modifier,
    // si le convoyeur est plein : c'est à l'appelant de décider quoi faire
    // (attendre, dévier le colis). [[nodiscard]] oblige à traiter ce cas.
    [[nodiscard]] bool deposer(const Colis& colis) { return file_.deposer(colis); }

    // Retire le colis en tête de file, ou std::nullopt si la file est vide.
    [[nodiscard]] std::optional<Colis> retirer() { return file_.retirer(); }

    // Consulte le colis en tête sans le retirer (nullptr si vide).
    // Le pointeur est invalidé par le prochain deposer() ou retirer().
    [[nodiscard]] const Colis* prochain() const noexcept { return file_.tete(); }

    [[nodiscard]] std::size_t taille() const noexcept { return file_.taille(); }
    [[nodiscard]] std::size_t capacite() const noexcept { return file_.capacite(); }
    [[nodiscard]] bool est_vide() const noexcept { return file_.est_vide(); }
    [[nodiscard]] bool est_plein() const noexcept { return file_.est_plein(); }
    [[nodiscard]] Duree duree_transit() const noexcept { return duree_transit_; }

private:
    Duree duree_transit_;
    TamponCirculaire<Colis> file_;
};

}  // namespace tri

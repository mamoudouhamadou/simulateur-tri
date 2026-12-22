#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "tri/evenement.hpp"
#include "tri/temps.hpp"

namespace tri {

// Échéancier : la file de priorité des événements à venir. La simulation
// extrait toujours l'événement le plus proche dans le temps, puis saute
// directement à son instant (il ne se passe rien entre deux événements).
//
// Structure : un tas binaire minimal dans un std::vector, géré avec
// std::push_heap et std::pop_heap.
//   - planifier : O(log n)
//   - extraire  : O(log n)
//   - consulter le prochain instant : O(1)
// On utilise les algorithmes de tas plutôt que std::priority_queue, car
// celle-ci n'expose que top() en référence constante : impossible d'en
// déplacer (std::move) l'élément, il faudrait le copier. pop_heap place
// l'élément prioritaire en fin de vecteur, d'où on peut le déplacer.
class Echeancier {
public:
    void planifier(Instant instant, ContenuEvenement contenu);

    // Retire et retourne l'événement le plus proche (le premier planifié
    // en cas d'égalité), ou std::nullopt si l'échéancier est vide.
    [[nodiscard]] std::optional<Evenement> extraire();

    [[nodiscard]] std::optional<Instant> prochain_instant() const noexcept;
    [[nodiscard]] bool est_vide() const noexcept { return tas_.empty(); }
    [[nodiscard]] std::size_t taille() const noexcept { return tas_.size(); }

private:
    // Les algorithmes de tas de la bibliothèque standard construisent un tas
    // maximal : l'élément « le plus grand » au sommet. En définissant
    // « plus grand » comme « plus tôt », on obtient un tas minimal en temps.
    struct PlusTardif {
        bool operator()(const Evenement& a, const Evenement& b) const noexcept {
            if (a.instant != b.instant) {
                return a.instant > b.instant;
            }
            return a.sequence > b.sequence;
        }
    };

    std::vector<Evenement> tas_;
    std::uint64_t prochaine_sequence_ = 0;
};

}  // namespace tri

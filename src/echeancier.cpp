#include "tri/echeancier.hpp"

#include <algorithm>
#include <utility>

namespace tri {

void Echeancier::planifier(Instant instant, ContenuEvenement contenu) {
    tas_.push_back(Evenement{instant, prochaine_sequence_++, std::move(contenu)});
    std::ranges::push_heap(tas_, PlusTardif{});
}

std::optional<Evenement> Echeancier::extraire() {
    if (tas_.empty()) {
        return std::nullopt;
    }
    // pop_heap échange le sommet avec le dernier élément puis rétablit le tas
    // sur les n - 1 premiers : l'événement prioritaire est alors en fin.
    std::ranges::pop_heap(tas_, PlusTardif{});
    Evenement prochain = std::move(tas_.back());
    tas_.pop_back();
    return prochain;
}

std::optional<Instant> Echeancier::prochain_instant() const noexcept {
    if (tas_.empty()) {
        return std::nullopt;
    }
    return tas_.front().instant;
}

}  // namespace tri

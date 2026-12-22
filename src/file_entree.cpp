#include "tri/file_entree.hpp"

#include <stdexcept>

namespace tri {

void FileFifo::ajouter(const Colis& colis) {
    file_.push_back(colis);
}

std::optional<Colis> FileFifo::retirer() {
    if (file_.empty()) {
        return std::nullopt;
    }
    Colis tete = file_.front();
    file_.pop_front();
    return tete;
}

namespace {

Duree valider_pas(Duree pas) {
    if (pas <= Duree::zero()) {
        throw std::invalid_argument("le pas de vieillissement doit etre strictement positif");
    }
    return pas;
}

}  // namespace

FileAvecVieillissement::FileAvecVieillissement(Duree pas)
    : FileEnTas(detail::ParEcheanceVirtuelle{valider_pas(pas)}) {}

}  // namespace tri

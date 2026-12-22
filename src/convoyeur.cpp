#include "tri/convoyeur.hpp"

#include <stdexcept>

namespace tri {

Convoyeur::Convoyeur(std::size_t capacite, Duree duree_transit)
    : capacite_(capacite), duree_transit_(duree_transit) {
    if (capacite_ == 0) {
        throw std::invalid_argument("la capacite d'un convoyeur doit etre positive");
    }
    if (duree_transit_ <= Duree::zero()) {
        throw std::invalid_argument("la duree de transit doit etre strictement positive");
    }
}

bool Convoyeur::deposer(const Colis& colis) {
    if (est_plein()) {
        return false;
    }
    file_.push_back(colis);
    return true;
}

std::optional<Colis> Convoyeur::retirer() {
    if (file_.empty()) {
        return std::nullopt;
    }
    Colis tete = file_.front();
    file_.pop_front();
    return tete;
}

const Colis* Convoyeur::prochain() const noexcept {
    return file_.empty() ? nullptr : &file_.front();
}

}  // namespace tri

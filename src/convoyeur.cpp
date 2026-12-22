#include "tri/convoyeur.hpp"

#include <stdexcept>

namespace tri {

namespace {

// Valide la capacité avant de construire le tampon (liste d'initialisation).
std::size_t valider_capacite(std::size_t capacite) {
    if (capacite == 0) {
        throw std::invalid_argument("la capacite d'un convoyeur doit etre positive");
    }
    return capacite;
}

}  // namespace

Convoyeur::Convoyeur(std::size_t capacite, Duree duree_transit)
    : duree_transit_(duree_transit), file_(valider_capacite(capacite)) {
    if (duree_transit_ <= Duree::zero()) {
        throw std::invalid_argument("la duree de transit doit etre strictement positive");
    }
}

}  // namespace tri

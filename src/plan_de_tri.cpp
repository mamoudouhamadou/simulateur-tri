#include "tri/plan_de_tri.hpp"

#include <stdexcept>
#include <string>

namespace tri {

PlanDeTri::PlanDeTri(std::uint16_t nombre_sorties, NumeroSortie sortie_rejet)
    : nombre_sorties_(nombre_sorties), sortie_rejet_(sortie_rejet) {
    if (nombre_sorties_ == 0) {
        throw std::invalid_argument("un plan de tri exige au moins une sortie");
    }
    if (sortie_rejet_.valeur >= nombre_sorties_) {
        throw std::invalid_argument("la sortie de rejet n'existe pas");
    }
}

void PlanDeTri::associer(const CodeDestination& code, NumeroSortie sortie) {
    if (sortie.valeur >= nombre_sorties_) {
        throw std::out_of_range("sortie " + std::to_string(sortie.valeur) +
                                " inexistante (sorties de 0 a " +
                                std::to_string(nombre_sorties_ - 1) + ")");
    }
    // insert_or_assign : insère, ou remplace la valeur si la clé existe déjà.
    table_.insert_or_assign(code, sortie);
}

NumeroSortie PlanDeTri::sortie_pour(const CodeDestination& code) const {
    // Une seule recherche dans la table (find), et non contains() suivi de at().
    const auto trouve = table_.find(code);
    return trouve != table_.end() ? trouve->second : sortie_rejet_;
}

bool PlanDeTri::connait(const CodeDestination& code) const {
    return table_.contains(code);
}

}  // namespace tri

#include "tri/plan_de_tri.hpp"

#include <stdexcept>
#include <string>

namespace tri {

PlanDeTri::PlanDeTri(std::uint16_t nombre_sorties, NumeroSortie sortie_rejet)
    : nombre_sorties_(nombre_sorties), sortie_rejet_(sortie_rejet) {
    if (nombre_sorties_ == 0) {
        throw std::invalid_argument("un plan de tri exige au moins une sortie");
    }
    if (nombre_sorties_ == absent) {
        throw std::invalid_argument("un plan de tri accepte au plus 65 534 sorties");
    }
    if (sortie_rejet_.valeur >= nombre_sorties_) {
        throw std::invalid_argument("la sortie de rejet n'existe pas");
    }
    table_.fill(absent);
}

void PlanDeTri::associer(const CodeDestination& code, NumeroSortie sortie) {
    if (sortie.valeur >= nombre_sorties_) {
        throw std::out_of_range("sortie " + std::to_string(sortie.valeur) +
                                " inexistante (sorties de 0 a " +
                                std::to_string(nombre_sorties_ - 1) + ")");
    }
    std::uint16_t& case_code = table_[code.indice()];
    if (case_code == absent) {
        ++nombre_associations_;  // nouvelle association ; sinon, remplacement
    }
    case_code = sortie.valeur;
}

}  // namespace tri

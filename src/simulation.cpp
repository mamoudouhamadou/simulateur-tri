#include "tri/simulation.hpp"

#include <numeric>
#include <stdexcept>
#include <utility>
#include <variant>

namespace tri {

Simulation::Simulation(PlanDeTri plan, std::vector<Convoyeur> convoyeurs, Duree duree_traitement,
                       std::unique_ptr<FileEntree> file_entree)
    : plan_(std::move(plan)),
      convoyeurs_(std::move(convoyeurs)),
      duree_traitement_(duree_traitement),
      attente_(std::move(file_entree)) {
    if (!attente_) {
        throw std::invalid_argument("la file d'entree est obligatoire");
    }
    if (convoyeurs_.size() != plan_.nombre_sorties()) {
        throw std::invalid_argument("il faut exactement un convoyeur par sortie du plan de tri");
    }
    if (duree_traitement_ <= Duree::zero()) {
        throw std::invalid_argument("la duree de traitement doit etre strictement positive");
    }
}

void Simulation::ajouter_arrivee(const Colis& colis) {
    if (colis.arrivee() < maintenant_) {
        throw std::invalid_argument("impossible de planifier une arrivee dans le passe");
    }
    echeancier_.planifier(colis.arrivee(), ArriveeColis{colis});
}

bool Simulation::executer_un_pas() {
    std::optional<Evenement> evenement = echeancier_.extraire();
    if (!evenement) {
        return false;
    }
    // L'horloge saute directement à l'instant de l'événement.
    maintenant_ = evenement->instant;
    // std::visit appelle la surcharge de traiter() qui correspond au type
    // réellement contenu dans le variant.
    std::visit([this](const auto& contenu) { traiter(contenu); }, evenement->contenu);
    return true;
}

void Simulation::executer() {
    while (executer_un_pas()) {
    }
}

void Simulation::executer_jusqua(Instant limite) {
    while (true) {
        const std::optional<Instant> prochain = echeancier_.prochain_instant();
        if (!prochain || *prochain > limite) {
            break;
        }
        executer_un_pas();
    }
    if (limite > maintenant_) {
        maintenant_ = limite;
    }
}

std::size_t Simulation::en_transit() const noexcept {
    return std::accumulate(convoyeurs_.begin(), convoyeurs_.end(), std::size_t{0},
                           [](std::size_t total, const Convoyeur& c) { return total + c.taille(); });
}

void Simulation::traiter(const ArriveeColis& evenement) {
    ++stats_.arrives;
    attente_->ajouter(evenement.colis);
    demarrer_traitement_si_possible();
}

void Simulation::traiter(const FinTraitement& /*evenement*/) {
    const Colis colis = *en_traitement_;
    en_traitement_.reset();

    const NumeroSortie sortie = plan_.sortie_pour(colis.destination());
    Convoyeur& convoyeur = convoyeurs_[sortie.valeur];
    if (convoyeur.deposer(colis)) {
        // Tous les colis d'un convoyeur ont la même durée de transit et y
        // entrent dans l'ordre : ils en sortent donc dans le même ordre, et
        // la FinTransit correspond toujours au colis en tête de file.
        echeancier_.planifier(maintenant_ + convoyeur.duree_transit(), FinTransit{sortie});
    } else {
        livrer(colis, plan_.sortie_rejet(), true);
    }
    demarrer_traitement_si_possible();
}

void Simulation::traiter(const FinTransit& evenement) {
    std::optional<Colis> colis = convoyeurs_[evenement.sortie.valeur].retirer();
    if (!colis) {
        // Impossible si l'invariant ci-dessus est respecté : c'est un bogue.
        throw std::logic_error("fin de transit sur un convoyeur vide");
    }
    livrer(*colis, evenement.sortie, false);
}

void Simulation::demarrer_traitement_si_possible() {
    if (en_traitement_) {
        return;
    }
    // La stratégie choisit le prochain colis ; std::nullopt si la file est vide.
    en_traitement_ = attente_->retirer();
    if (!en_traitement_) {
        return;
    }
    echeancier_.planifier(maintenant_ + duree_traitement_, FinTraitement{});
}

void Simulation::livrer(const Colis& colis, NumeroSortie sortie, bool deborde) {
    ++stats_.livres;
    if (deborde) {
        ++stats_.debordements;
    }
    livraisons_.push_back(
        Livraison{colis.id(), colis.priorite(), sortie, colis.arrivee(), maintenant_, deborde});
}

}  // namespace tri

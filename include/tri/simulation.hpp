#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include "tri/colis.hpp"
#include "tri/convoyeur.hpp"
#include "tri/echeancier.hpp"
#include "tri/file_entree.hpp"
#include "tri/identifiants.hpp"
#include "tri/plan_de_tri.hpp"
#include "tri/priorite.hpp"
#include "tri/temps.hpp"

namespace tri {

// Trace d'un colis arrivé dans sa goulotte.
struct Livraison {
    IdColis colis;
    Priorite priorite;
    NumeroSortie sortie;
    Instant arrivee;    // entrée dans le centre
    Instant livraison;  // arrivée dans la goulotte
    // Vrai si le convoyeur de sa sortie était plein : le colis a alors été
    // dévié directement vers la goulotte de rejet.
    bool deborde;

    friend bool operator==(const Livraison&, const Livraison&) = default;
};

struct Statistiques {
    std::size_t arrives = 0;
    std::size_t livres = 0;
    std::size_t debordements = 0;
};

// Simulation à événements discrets d'un centre de tri.
//
// Parcours d'un colis :
//   arrivée → file d'attente d'entrée (stratégie au choix) → trieuse (un colis à la fois,
//   durée de traitement fixe) → convoyeur de sa sortie (durée de transit)
//   → goulotte.
// Si le convoyeur de la sortie est plein, le colis déborde vers la goulotte
// de rejet.
//
// Le temps ne s'écoule pas en continu : la simulation saute d'un événement
// à l'autre. Son coût dépend du nombre d'événements (3 par colis, chacun en
// O(log n) dans l'échéancier), et non de la durée simulée.
class Simulation {
public:
    // Un convoyeur par sortie du plan (rejet compris). Lance
    // std::invalid_argument si le nombre de convoyeurs ne correspond pas
    // ou si la durée de traitement n'est pas strictement positive.
    // La file d'entrée décide de l'ordre de passage à la trieuse (FIFO par défaut).
    Simulation(PlanDeTri plan, std::vector<Convoyeur> convoyeurs, Duree duree_traitement,
               std::unique_ptr<FileEntree> file_entree = std::make_unique<FileFifo>());

    // Planifie l'arrivée d'un colis à son instant d'arrivée. Lance
    // std::invalid_argument si cet instant est déjà passé.
    void ajouter_arrivee(const Colis& colis);

    // Traite le prochain événement. Retourne false s'il n'en reste aucun.
    bool executer_un_pas();

    // Traite tous les événements jusqu'à épuisement.
    void executer();

    // Traite les événements dont l'instant est inférieur ou égal à la limite,
    // puis avance l'horloge jusqu'à la limite.
    void executer_jusqua(Instant limite);

    [[nodiscard]] Instant maintenant() const noexcept { return maintenant_; }
    [[nodiscard]] const Statistiques& statistiques() const noexcept { return stats_; }
    [[nodiscard]] const std::vector<Livraison>& livraisons() const noexcept { return livraisons_; }

    [[nodiscard]] std::size_t en_attente() const noexcept { return attente_->taille(); }
    [[nodiscard]] std::string_view strategie() const noexcept { return attente_->nom(); }
    [[nodiscard]] bool trieuse_occupee() const noexcept { return en_traitement_.has_value(); }
    [[nodiscard]] std::size_t en_transit() const noexcept;

private:
    void traiter(const ArriveeColis& evenement);
    void traiter(const FinTraitement& evenement);
    void traiter(const FinTransit& evenement);

    void demarrer_traitement_si_possible();
    void livrer(const Colis& colis, NumeroSortie sortie, bool deborde);

    PlanDeTri plan_;
    std::vector<Convoyeur> convoyeurs_;  // indexé par numéro de sortie : accès O(1)
    Duree duree_traitement_;

    Echeancier echeancier_;
    Instant maintenant_{};

    // unique_ptr : la simulation est seule propriétaire de sa stratégie ;
    // elle devient donc déplaçable mais non copiable.
    std::unique_ptr<FileEntree> attente_;
    std::optional<Colis> en_traitement_;

    Statistiques stats_;
    std::vector<Livraison> livraisons_;
};

}  // namespace tri

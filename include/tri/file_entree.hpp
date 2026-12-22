#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <optional>
#include <string_view>
#include <vector>

#include "tri/colis.hpp"
#include "tri/temps.hpp"

namespace tri {

// File d'attente à l'entrée du centre : décide quel colis la trieuse
// traite ensuite. C'est le point de variation des stratégies de tri.
//
// Interface virtuelle (et non std::variant) : l'ensemble des stratégies est
// ouvert, on doit pouvoir en ajouter une sans modifier la simulation.
// Le coût d'un appel virtuel est négligeable ici (un appel par colis).
class FileEntree {
public:
    FileEntree() = default;
    virtual ~FileEntree() = default;

    // Copie interdite : copier par la classe de base « tronquerait » l'objet
    // (slicing). Une stratégie est détenue par un std::unique_ptr.
    FileEntree(const FileEntree&) = delete;
    FileEntree& operator=(const FileEntree&) = delete;
    FileEntree(FileEntree&&) = delete;
    FileEntree& operator=(FileEntree&&) = delete;

    virtual void ajouter(const Colis& colis) = 0;

    // Retire le prochain colis à traiter, ou std::nullopt si la file est vide.
    [[nodiscard]] virtual std::optional<Colis> retirer() = 0;

    [[nodiscard]] virtual std::size_t taille() const noexcept = 0;
    [[nodiscard]] virtual std::string_view nom() const noexcept = 0;

    [[nodiscard]] bool est_vide() const noexcept { return taille() == 0; }
};

// Premier arrivé, premier servi. std::deque : ajout et retrait en O(1).
class FileFifo final : public FileEntree {
public:
    void ajouter(const Colis& colis) override;
    [[nodiscard]] std::optional<Colis> retirer() override;
    [[nodiscard]] std::size_t taille() const noexcept override { return file_.size(); }
    [[nodiscard]] std::string_view nom() const noexcept override { return "fifo"; }

private:
    std::deque<Colis> file_;
};

namespace detail {

// File de priorité générique sur un tas binaire : ajout et retrait en
// O(log n). PlusUrgent(a, b) est vrai si « a » doit passer avant « b ».
// Template : le comparateur est connu à la compilation et peut être inliné.
template <typename PlusUrgent>
class FileEnTas : public FileEntree {
public:
    explicit FileEnTas(PlusUrgent plus_urgent) : plus_urgent_(plus_urgent) {}

    void ajouter(const Colis& colis) override {
        tas_.push_back(colis);
        std::ranges::push_heap(tas_, moins_urgent());
    }

    [[nodiscard]] std::optional<Colis> retirer() override {
        if (tas_.empty()) {
            return std::nullopt;
        }
        std::ranges::pop_heap(tas_, moins_urgent());
        Colis prochain = tas_.back();
        tas_.pop_back();
        return prochain;
    }

    [[nodiscard]] std::size_t taille() const noexcept override { return tas_.size(); }

private:
    // Les algorithmes de tas placent au sommet le « plus grand » élément :
    // « a est plus petit que b » doit donc signifier « a est moins urgent ».
    [[nodiscard]] auto moins_urgent() const {
        return [this](const Colis& a, const Colis& b) { return plus_urgent_(b, a); };
    }

    PlusUrgent plus_urgent_;
    std::vector<Colis> tas_;
};

struct ParPriorite {
    bool operator()(const Colis& a, const Colis& b) const noexcept { return est_plus_urgent(a, b); }
};

// Vieillissement : la priorité effective d'un colis croît avec son attente,
// d'un niveau par « pas ». À l'instant t :
//     priorité effective = priorité + (t - arrivée) / pas
// Comparer deux colis au même instant t revient à comparer
//     arrivée - priorité × pas
// car t s'annule. Cette « échéance virtuelle » ne dépend pas du temps :
// l'ordre entre deux colis ne change jamais, un simple tas suffit.
struct ParEcheanceVirtuelle {
    Duree pas;

    [[nodiscard]] Instant echeance(const Colis& colis) const noexcept {
        return colis.arrivee() - pas * static_cast<Duree::rep>(colis.priorite());
    }

    bool operator()(const Colis& a, const Colis& b) const noexcept {
        const Instant ea = echeance(a);
        const Instant eb = echeance(b);
        if (ea != eb) {
            return ea < eb;
        }
        return est_plus_urgent(a, b);
    }
};

}  // namespace detail

// Priorité stricte : toujours le colis le plus urgent (est_plus_urgent).
// Risque : sous forte charge, les colis économiques peuvent attendre
// indéfiniment (famine).
class FilePrioritaire final : public detail::FileEnTas<detail::ParPriorite> {
public:
    FilePrioritaire() : FileEnTas(detail::ParPriorite{}) {}
    [[nodiscard]] std::string_view nom() const noexcept override { return "priorite"; }
};

// Priorité avec vieillissement : un colis qui attend gagne un niveau de
// priorité par « pas ». Un express garde 2 × pas d'avance sur un économique,
// mais aucun colis n'attend indéfiniment.
// Cas limites : pas → 0 donne la FIFO ; pas → ∞ donne la priorité stricte.
class FileAvecVieillissement final : public detail::FileEnTas<detail::ParEcheanceVirtuelle> {
public:
    // Lance std::invalid_argument si le pas n'est pas strictement positif.
    explicit FileAvecVieillissement(Duree pas);
    [[nodiscard]] std::string_view nom() const noexcept override { return "vieillissement"; }
};

}  // namespace tri

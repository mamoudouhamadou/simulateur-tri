#pragma once

// Structures concurrentes de celles du noyau, écrites pour être mesurées
// contre elles. Elles respectent la même interface que la structure
// qu'elles remplaceraient, et sont vérifiées par tests/test_alternatives.cpp.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <list>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "tri/code_destination.hpp"
#include "tri/evenement.hpp"
#include "tri/identifiants.hpp"
#include "tri/temps.hpp"

namespace tri::alternatives {

// ---------------------------------------------------------------------------
// Files FIFO bornées (concurrentes de Convoyeur, sur tampon circulaire)
// ---------------------------------------------------------------------------

// File sur std::deque : la structure initiale du convoyeur. Des blocs de
// taille fixe, alloués et libérés au fil des dépôts et des retraits.
template <typename T>
class DequeBornee {
public:
    explicit DequeBornee(std::size_t capacite) : capacite_(capacite) {}

    [[nodiscard]] bool deposer(const T& valeur) {
        if (file_.size() == capacite_) {
            return false;
        }
        file_.push_back(valeur);
        return true;
    }

    [[nodiscard]] std::optional<T> retirer() {
        if (file_.empty()) {
            return std::nullopt;
        }
        std::optional<T> tete{file_.front()};
        file_.pop_front();
        return tete;
    }

    [[nodiscard]] std::size_t taille() const noexcept { return file_.size(); }

private:
    std::size_t capacite_;
    std::deque<T> file_;
};

// File sur liste chaînée : un nœud alloué par élément, dispersé en mémoire.
template <typename T>
class ListeBornee {
public:
    explicit ListeBornee(std::size_t capacite) : capacite_(capacite) {}

    [[nodiscard]] bool deposer(const T& valeur) {
        if (file_.size() == capacite_) {
            return false;
        }
        file_.push(valeur);
        return true;
    }

    [[nodiscard]] std::optional<T> retirer() {
        if (file_.empty()) {
            return std::nullopt;
        }
        std::optional<T> tete{file_.front()};
        file_.pop();
        return tete;
    }

    [[nodiscard]] std::size_t taille() const noexcept { return file_.size(); }

private:
    std::size_t capacite_;
    std::queue<T, std::list<T>> file_;
};

// ---------------------------------------------------------------------------
// Tables d'acheminement (concurrentes de PlanDeTri, table à adressage direct)
// ---------------------------------------------------------------------------

// Table de hachage : la structure initiale du plan de tri. O(1) en moyenne,
// mais un calcul de hachage, une division par le nombre d'alvéoles et des
// nœuds alloués séparément (listes chaînées dans les alvéoles).
class PlanHachage {
public:
    explicit PlanHachage(NumeroSortie rejet) : rejet_(rejet) {}
    void associer(const CodeDestination& code, NumeroSortie sortie) {
        table_.insert_or_assign(code, sortie);
    }
    [[nodiscard]] NumeroSortie sortie_pour(const CodeDestination& code) const {
        const auto trouve = table_.find(code);
        return trouve != table_.end() ? trouve->second : rejet_;
    }

private:
    NumeroSortie rejet_;
    std::unordered_map<CodeDestination, NumeroSortie> table_;
};

// Arbre rouge-noir : recherche en O(log n), une allocation par nœud.
class PlanArbre {
public:
    explicit PlanArbre(NumeroSortie rejet) : rejet_(rejet) {}
    void associer(const CodeDestination& code, NumeroSortie sortie) {
        table_.insert_or_assign(code.cle(), sortie);
    }
    [[nodiscard]] NumeroSortie sortie_pour(const CodeDestination& code) const {
        const auto trouve = table_.find(code.cle());
        return trouve != table_.end() ? trouve->second : rejet_;
    }

private:
    NumeroSortie rejet_;
    std::map<std::uint32_t, NumeroSortie> table_;
};

// Vecteur trié (« flat map ») : recherche dichotomique en O(log n) sur une
// zone contiguë ; insertion en O(n), acceptable pour une table construite
// une fois puis seulement consultée.
class PlanVecteurTrie {
public:
    explicit PlanVecteurTrie(NumeroSortie rejet) : rejet_(rejet) {}
    void associer(const CodeDestination& code, NumeroSortie sortie) {
        const std::uint32_t cle = code.cle();
        const auto position = std::ranges::lower_bound(table_, cle, {}, &Entree::cle);
        if (position != table_.end() && position->cle == cle) {
            position->sortie = sortie;
        } else {
            table_.insert(position, Entree{cle, sortie});
        }
    }
    [[nodiscard]] NumeroSortie sortie_pour(const CodeDestination& code) const {
        const std::uint32_t cle = code.cle();
        const auto position = std::ranges::lower_bound(table_, cle, {}, &Entree::cle);
        return (position != table_.end() && position->cle == cle) ? position->sortie : rejet_;
    }

private:
    struct Entree {
        std::uint32_t cle;
        NumeroSortie sortie;
    };
    NumeroSortie rejet_;
    std::vector<Entree> table_;
};

// ---------------------------------------------------------------------------
// Échéanciers (concurrents d'Echeancier, tas binaire sur std::vector)
// ---------------------------------------------------------------------------

struct PlusTot {
    bool operator()(const Evenement& a, const Evenement& b) const noexcept {
        if (a.instant != b.instant) {
            return a.instant < b.instant;
        }
        return a.sequence < b.sequence;
    }
};

struct PlusTardif {
    bool operator()(const Evenement& a, const Evenement& b) const noexcept {
        return PlusTot{}(b, a);
    }
};

// Arbre rouge-noir ordonné : O(log n) aussi, mais un nœud alloué par événement.
// Le numéro de séquence rend chaque événement unique : un std::set suffit.
class EcheancierArbre {
public:
    void planifier(Instant instant, ContenuEvenement contenu) {
        ensemble_.insert(Evenement{instant, sequence_++, std::move(contenu)});
    }
    [[nodiscard]] std::optional<Evenement> extraire() {
        if (ensemble_.empty()) {
            return std::nullopt;
        }
        // extract (C++17) détache le nœud sans copier l'élément, qu'on déplace.
        auto noeud = ensemble_.extract(ensemble_.begin());
        return std::move(noeud.value());
    }
    [[nodiscard]] std::size_t taille() const noexcept { return ensemble_.size(); }

private:
    std::set<Evenement, PlusTot> ensemble_;
    std::uint64_t sequence_ = 0;
};

// std::priority_queue : même tas binaire, mais top() est constant :
// l'événement doit être copié avant pop().
class EcheancierPriorityQueue {
public:
    void planifier(Instant instant, ContenuEvenement contenu) {
        file_.push(Evenement{instant, sequence_++, std::move(contenu)});
    }
    [[nodiscard]] std::optional<Evenement> extraire() {
        if (file_.empty()) {
            return std::nullopt;
        }
        Evenement prochain = file_.top();  // copie obligatoire
        file_.pop();
        return prochain;
    }
    [[nodiscard]] std::size_t taille() const noexcept { return file_.size(); }

private:
    std::priority_queue<Evenement, std::vector<Evenement>, PlusTardif> file_;
    std::uint64_t sequence_ = 0;
};

}  // namespace tri::alternatives

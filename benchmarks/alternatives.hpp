#pragma once

// Structures concurrentes de celles du noyau, écrites pour être mesurées
// contre elles. Elles respectent la même interface que la structure
// qu'elles remplaceraient, et sont vérifiées par tests/test_alternatives.cpp.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "tri/code_destination.hpp"
#include "tri/evenement.hpp"
#include "tri/identifiants.hpp"
#include "tri/temps.hpp"

namespace tri::alternatives {

// ---------------------------------------------------------------------------
// Files FIFO bornées (concurrentes de Convoyeur, sur std::deque)
// ---------------------------------------------------------------------------

// Tampon circulaire : un tableau de taille fixe et deux indices (tête, taille).
// Les éléments ne bougent jamais ; l'indice de fin « fait le tour » du tableau.
// Une seule zone de mémoire contiguë, allouée une fois : très bonne localité.
//
// Le stockage est un std::vector rempli au fil des premiers dépôts, puis
// réutilisé par affectation : T n'a pas besoin de constructeur par défaut
// (Colis n'en a pas). Limite : un élément retiré reste en mémoire jusqu'à ce
// que sa case soit réutilisée, ce qui convient à des valeurs légères.
template <typename T>
class TamponCirculaire {
public:
    explicit TamponCirculaire(std::size_t capacite) : capacite_(capacite) {
        if (capacite_ == 0) {
            throw std::invalid_argument("la capacite doit etre positive");
        }
        stockage_.reserve(capacite_);
    }

    [[nodiscard]] bool deposer(const T& valeur) {
        if (taille_ == capacite_) {
            return false;
        }
        std::size_t fin = tete_ + taille_;
        if (fin >= capacite_) {
            fin -= capacite_;  // évite l'opérateur %, plus coûteux qu'une soustraction
        }
        // Les cases sont écrites pour la première fois dans l'ordre 0, 1, 2… :
        // une case jamais écrite est toujours la suivante du vecteur.
        if (fin == stockage_.size()) {
            stockage_.push_back(valeur);
        } else {
            stockage_[fin] = valeur;
        }
        ++taille_;
        return true;
    }

    [[nodiscard]] std::optional<T> retirer() {
        if (taille_ == 0) {
            return std::nullopt;
        }
        std::optional<T> tete{stockage_[tete_]};
        tete_ = (tete_ + 1 == capacite_) ? 0 : tete_ + 1;
        --taille_;
        return tete;
    }

    [[nodiscard]] std::size_t taille() const noexcept { return taille_; }
    [[nodiscard]] std::size_t capacite() const noexcept { return capacite_; }

private:
    std::size_t capacite_;
    std::size_t tete_ = 0;
    std::size_t taille_ = 0;
    std::vector<T> stockage_;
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
// Tables d'acheminement (concurrentes de PlanDeTri, sur std::unordered_map)
// ---------------------------------------------------------------------------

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

// Table à adressage direct : chaque code possible a sa case, calculée par
// une formule (lettre × chiffre × lettre = 26 × 10 × 26 = 6 760 cases).
// Recherche en O(1) dans le pire cas, sans hachage ni collision ;
// 13,5 Kio de mémoire, qui tiennent dans le cache du processeur.
class PlanTableDirecte {
public:
    explicit PlanTableDirecte(NumeroSortie rejet) : rejet_(rejet) { table_.fill(absent); }
    void associer(const CodeDestination& code, NumeroSortie sortie) {
        table_[indice(code)] = sortie.valeur;
    }
    [[nodiscard]] NumeroSortie sortie_pour(const CodeDestination& code) const {
        const std::uint16_t valeur = table_[indice(code)];
        return valeur == absent ? rejet_ : NumeroSortie{valeur};
    }

private:
    static constexpr std::uint16_t absent = 0xFFFF;
    static constexpr std::size_t nombre_cases = 26 * 10 * 26;

    static std::size_t indice(const CodeDestination& code) noexcept {
        const auto texte = code.texte();
        const auto lettre1 = static_cast<std::size_t>(texte[0] - 'A');
        const auto chiffre = static_cast<std::size_t>(texte[1] - '0');
        const auto lettre2 = static_cast<std::size_t>(texte[2] - 'A');
        return (lettre1 * 10 + chiffre) * 26 + lettre2;
    }

    NumeroSortie rejet_;
    std::array<std::uint16_t, nombre_cases> table_{};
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

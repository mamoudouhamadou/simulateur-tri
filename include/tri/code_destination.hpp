#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>

namespace tri {

// Code de destination d'un colis : une région de tri d'acheminement (RTA)
// canadienne, c'est-à-dire les trois premiers caractères d'un code postal
// (lettre, chiffre, lettre ; ex. « G1V »).
//
// Choix de représentation : un std::array<char, 3> plutôt qu'un std::string.
// La taille est fixe, il n'y a aucune allocation dynamique, et l'objet est
// trivialement copiable : un colis reste donc petit et peu coûteux à copier.
class CodeDestination {
public:
    // Valide et normalise (majuscules) un code. Lance std::invalid_argument
    // si le texte n'est pas une RTA valide. C'est la seule façon de créer
    // un CodeDestination : un objet existant est donc toujours valide.
    [[nodiscard]] static CodeDestination depuis(std::string_view texte);

    [[nodiscard]] std::string_view texte() const noexcept {
        return {caracteres_.data(), caracteres_.size()};
    }

    // Empaquette les trois caractères dans un entier de 32 bits
    // (8 bits par caractère). Deux codes différents donnent toujours
    // deux clés différentes : c'est la base du hachage, sans collision.
    [[nodiscard]] constexpr std::uint32_t cle() const noexcept {
        return (octet(caracteres_[0]) << 16U) | (octet(caracteres_[1]) << 8U) |
               octet(caracteres_[2]);
    }

    // Nombre d'indices possibles : lettre × chiffre × lettre = 26 × 10 × 26.
    static constexpr std::size_t nombre_indices = 26 * 10 * 26;

    // Indice dense et unique dans [0, nombre_indices) : un « hachage parfait »
    // propre au format lettre-chiffre-lettre. Il permet une table à adressage
    // direct (voir PlanDeTri), sans collision ni calcul de hachage.
    [[nodiscard]] constexpr std::size_t indice() const noexcept {
        const auto lettre1 = static_cast<std::size_t>(caracteres_[0] - 'A');
        const auto chiffre = static_cast<std::size_t>(caracteres_[1] - '0');
        const auto lettre2 = static_cast<std::size_t>(caracteres_[2] - 'A');
        return (lettre1 * 10 + chiffre) * 26 + lettre2;
    }

    friend bool operator==(const CodeDestination&, const CodeDestination&) = default;

private:
    explicit CodeDestination(std::array<char, 3> caracteres) noexcept
        : caracteres_(caracteres) {}

    static constexpr std::uint32_t octet(char c) noexcept {
        return static_cast<unsigned char>(c);
    }

    std::array<char, 3> caracteres_;
};

}  // namespace tri

// Spécialisation de std::hash : nécessaire pour utiliser CodeDestination
// comme clé d'un std::unordered_map (voir PlanDeTri).
template <>
struct std::hash<tri::CodeDestination> {
    std::size_t operator()(const tri::CodeDestination& code) const noexcept {
        return std::hash<std::uint32_t>{}(code.cle());
    }
};

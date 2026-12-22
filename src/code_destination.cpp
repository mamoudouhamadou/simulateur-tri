#include "tri/code_destination.hpp"

#include <stdexcept>
#include <string>

namespace tri {

namespace {

// Règles de Postes Canada pour une RTA :
// - première lettre : désigne la province ou le territoire, certaines lettres
//   ne sont jamais utilisées ;
// - troisième lettre : D, F, I, O, Q et U sont exclues (confusion à la lecture).
constexpr std::string_view premieres_lettres_permises = "ABCEGHJKLMNPRSTVXY";
constexpr std::string_view lettres_exclues = "DFIOQU";

// Conversion ASCII explicite : std::toupper dépend de la locale active.
constexpr char en_majuscule(char c) noexcept {
    return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
}

constexpr bool est_lettre(char c) noexcept { return c >= 'A' && c <= 'Z'; }
constexpr bool est_chiffre(char c) noexcept { return c >= '0' && c <= '9'; }

[[noreturn]] void refuser(std::string_view texte) {
    throw std::invalid_argument("code de destination invalide : \"" + std::string(texte) +
                                "\" (format attendu : lettre, chiffre, lettre, ex. G1V)");
}

}  // namespace

CodeDestination CodeDestination::depuis(std::string_view texte) {
    if (texte.size() != 3) {
        refuser(texte);
    }

    const std::array<char, 3> c{en_majuscule(texte[0]), texte[1], en_majuscule(texte[2])};

    const bool valide = premieres_lettres_permises.find(c[0]) != std::string_view::npos &&
                        est_chiffre(c[1]) && est_lettre(c[2]) &&
                        lettres_exclues.find(c[2]) == std::string_view::npos;
    if (!valide) {
        refuser(texte);
    }
    return CodeDestination{c};
}

}  // namespace tri

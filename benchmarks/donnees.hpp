#pragma once

// Données d'entrée des benchmarks, générées une fois et hors de la zone mesurée.

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "tri/code_destination.hpp"
#include "tri/colis.hpp"

namespace tri::bench {

// Tous les codes de destination valides : 18 × 10 × 20 = 3 600 codes.
inline std::vector<CodeDestination> tous_les_codes() {
    constexpr std::string_view premieres = "ABCEGHJKLMNPRSTVXY";
    constexpr std::string_view exclues = "DFIOQU";
    std::vector<CodeDestination> codes;
    for (const char premiere : premieres) {
        for (char chiffre = '0'; chiffre <= '9'; ++chiffre) {
            for (char troisieme = 'A'; troisieme <= 'Z'; ++troisieme) {
                if (exclues.find(troisieme) == std::string_view::npos) {
                    codes.push_back(CodeDestination::depuis(std::string{premiere, chiffre, troisieme}));
                }
            }
        }
    }
    return codes;
}

// Mélange reproductible (graine fixe).
template <typename T>
void melanger(std::vector<T>& valeurs, std::uint64_t graine) {
    std::mt19937_64 moteur(graine);
    for (std::size_t i = valeurs.size(); i > 1; --i) {
        const auto j = static_cast<std::size_t>(moteur() % i);
        std::swap(valeurs[i - 1], valeurs[j]);
    }
}

inline Colis un_colis(std::uint64_t id) {
    return Colis{IdColis{id}, CodeDestination::depuis("G1V"), 1'000, Priorite::Standard,
                 Instant{}};
}

}  // namespace tri::bench

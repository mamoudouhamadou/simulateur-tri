#pragma once

#include <chrono>

namespace tri {

// Horloge de la simulation. Elle ne lit jamais l'heure réelle : le temps
// n'avance que lorsque la simulation traite un événement. Définir une horloge
// dédiée permet d'utiliser std::chrono (unités vérifiées à la compilation)
// sans pouvoir confondre un instant simulé avec un instant réel.
struct HorlogeSimulee {
    using duration = std::chrono::milliseconds;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = std::chrono::time_point<HorlogeSimulee, duration>;
    static constexpr bool is_steady = true;
};

// Durée simulée (ex. temps de transit sur un convoyeur).
using Duree = HorlogeSimulee::duration;

// Instant simulé, mesuré depuis le début de la simulation.
// Le typage interdit les opérations absurdes : additionner deux instants
// ne compile pas, alors qu'instant + durée et instant - instant sont permis.
using Instant = HorlogeSimulee::time_point;

}  // namespace tri

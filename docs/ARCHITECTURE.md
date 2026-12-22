# Architecture

## Organisation du code

Tout le code métier se trouve dans une bibliothèque statique, `tri::noyau`, sans point d'entrée. Les tests, les mesures de performance et l'exécutable de simulation se lient à cette bibliothèque. Ainsi, le code testé est exactement celui qui est exécuté.

L'exigence C++20 est déclarée sur la cible (`target_compile_features`) et non par une variable globale : toute cible liée à `tri::noyau` en hérite.

## Modèle du domaine

### Types forts

`IdColis` et `NumeroSortie` sont des structures qui enveloppent un entier. Passer l'un à la place de l'autre provoque une erreur de compilation, sans coût à l'exécution. Les comparaisons sont générées par `operator<=>` par défaut.

### Temps simulé

Une horloge dédiée, `HorlogeSimulee`, définit les types `Instant` et `Duree` à partir de `std::chrono`. Le temps ne provient jamais de l'horloge système : il n'avance qu'au rythme des événements traités, ce qui rend la simulation reproductible. Le typage interdit les opérations sans signification, comme additionner deux instants.

### `CodeDestination`

- Représentation : `std::array<char, 3>`, de taille fixe, sans allocation dynamique et trivialement copiable.
- Construction uniquement par `CodeDestination::depuis`, qui valide le format (lettre, chiffre, lettre) et les lettres exclues par Postes Canada. Un objet existant est donc toujours valide.
- Hachage : les trois caractères sont empaquetés dans un entier de 32 bits (`cle()`). Deux codes distincts produisent toujours deux clés distinctes.

### `Colis`

- Objet-valeur immuable, validé à la construction : poids de 1 à 30 000 g, arrivée postérieure au début de la simulation.
- Poids en grammes entiers plutôt qu'en `double` : aucune erreur d'arrondi et des comparaisons exactes.
- `est_plus_urgent` définit l'ordre de traitement : priorité décroissante, puis arrivée croissante, puis identifiant croissant. Le dernier critère rend l'ordre total, donc la simulation déterministe. Il s'agit d'un ordre strict, utilisable par `std::sort` et par une file de priorité.

### `Convoyeur`

File FIFO de capacité bornée, implémentée avec `std::deque`.

| Opération | Complexité |
|---|---|
| `deposer` (ajout en fin) | O(1) |
| `retirer` (retrait en tête) | O(1) |
| `prochain` (consultation) | O(1) |

Un `std::vector` imposerait un retrait en tête en O(n). Un dépôt sur un convoyeur plein est refusé (`[[nodiscard]] bool`) : la décision (attendre, dévier) revient à l'appelant. Une file circulaire sur un tableau fixe sera comparée lors des mesures de performance.

### `PlanDeTri`

Table d'acheminement implémentée avec `std::unordered_map<CodeDestination, NumeroSortie>`.

| Opération | Complexité moyenne | Pire cas |
|---|---|---|
| `associer` | O(1) | O(n) |
| `sortie_pour` | O(1) | O(n) |

Un `std::map` offrirait O(log n) et un parcours ordonné, dont le tri n'a pas besoin. Un code inconnu est dirigé vers la sortie de rejet plutôt que de provoquer une erreur : un colis mal adressé ne doit pas arrêter le centre de tri.

## Qualité

- Avertissements stricts (`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow …` ou `/W4 /permissive-`), traités comme des erreurs dans le préréglage `dev`.
- GoogleTest téléchargé à une version figée et vérifiée par empreinte SHA-256.

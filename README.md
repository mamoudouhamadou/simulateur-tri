# Simulateur de tri de colis

Simuler un centre de tri de colis (convoyeurs, files d'attente, priorités, sorties) afin de comparer des structures de données et des stratégies de tri, en mesurant leur complexité et leurs performances.

> Projet en cours de développement. Les résultats chiffrés seront ajoutés avec les mesures de performance.

## Stack

- C++20
- CMake (préréglages `CMakePresets.json`) et Ninja
- GoogleTest

## Modèle du domaine

| Élément | Rôle |
|---|---|
| `Colis` | Objet-valeur immuable : identifiant, destination, poids en grammes, priorité, instant d'arrivée |
| `CodeDestination` | Région de tri d'acheminement canadienne validée (ex. `G1V`) |
| `Priorite` | `Economique`, `Standard`, `Express` |
| `Convoyeur` | File FIFO de capacité bornée, avec une durée de transit |
| `PlanDeTri` | Table d'acheminement : destination → sortie, avec une sortie de rejet |

Les choix de structures de données sont détaillés dans [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Compiler et tester

Prérequis : CMake 3.25 ou plus récent, Ninja et un compilateur C++20 (GCC 12+, Clang 16+ ou MSVC 19.34+).

```bash
cmake --preset dev
```

```bash
cmake --build --preset dev
```

```bash
ctest --preset dev
```

Le préréglage `dev` compile en mode Debug et traite les avertissements comme des erreurs. Le préréglage `release` compile en mode optimisé.

## Structure

```
include/tri/   en-têtes publics du domaine
src/           implémentations
tests/         tests GoogleTest
cmake/         fonctions CMake (avertissements du compilateur)
```

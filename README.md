# Simulateur de tri de colis

Simuler un centre de tri de colis (convoyeurs, files d'attente, priorités, sorties) afin de comparer des structures de données et des stratégies de tri, en mesurant leur complexité et leurs performances.

> Projet en cours de développement. Les mesures de performance des structures de données seront ajoutées.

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
| `Echeancier` | File de priorité des événements à venir (tas binaire) |
| `Simulation` | Simulation à événements discrets : file d'entrée, trieuse, convoyeurs, goulottes |
| `GenerateurColis` | Flux de colis pseudo-aléatoire et reproductible (arrivées de Poisson, graine fixe) |
| `FileEntree` | Stratégie d'ordre de passage à la trieuse : FIFO, priorité stricte, priorité avec vieillissement |
| `analyser` | Temps de séjour par priorité : moyenne, 95e centile, maximum |

Parcours d'un colis : arrivée → file d'attente d'entrée → trieuse → convoyeur de sa sortie → goulotte. Un colis dont le convoyeur est plein déborde vers la goulotte de rejet. La même graine produit la même simulation, sur toutes les plateformes.

Les choix de structures de données sont détaillés dans [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Comparaison des stratégies de file d'entrée

L'exécutable `comparer_strategies` soumet le même flux de 20 000 colis (graine 2026) à chaque stratégie, pour trois niveaux de charge. Centre simulé : une trieuse (500 ms par colis), 7 sorties desservies et une sortie de rejet, convoyeurs de 12 places avec 20 s de transit. Répartition des colis : 10 % express, 60 % standard, 30 % économique. Le vieillissement fait gagner un niveau de priorité par 30 s d'attente.

Temps de séjour (de l'arrivée à la goulotte), en secondes :

| Charge | Stratégie | Express moy. / p95 | Standard moy. / p95 | Économique moy. / p95 / max | Tous moy. |
|---|---|---|---|---|---|
| 80 % | FIFO | 21,5 / 23,7 | 21,5 / 24,0 | 21,5 / 23,9 / 31,9 | 21,5 |
| 80 % | Priorité stricte | 20,7 / 21,0 | 21,0 / 22,1 | 22,8 / 29,3 / 51,8 | 21,5 |
| 80 % | Vieillissement | 20,7 / 21,0 | 21,0 / 22,1 | 22,8 / 29,3 / 51,8 | 21,5 |
| 95 % | FIFO | 26,3 / 38,9 | 26,4 / 38,5 | 26,5 / 39,2 / 57,8 | 26,4 |
| 95 % | Priorité stricte | 20,8 / 21,0 | 21,3 / 22,9 | 38,7 / 88,0 / 132,1 | 26,4 |
| 95 % | Vieillissement | 20,8 / 21,0 | 22,7 / 30,6 | 35,8 / 62,7 / 81,1 | 26,4 |
| 110 % | FIFO | 513,1 / 964,0 | 514,4 / 959,4 | 511,6 / 959,0 / 1 002,5 | 513,4 |
| 110 % | Priorité stricte | 20,8 / 21,0 | 21,7 / 24,1 | 1 665,6 / 2 919,6 / 3 060,5 | 513,4 |
| 110 % | Vieillissement | 474,7 / 922,3 | 507,6 / 951,5 | 537,8 / 983,3 / 1 021,2 | 513,4 |

Constats :

- **Le séjour moyen global est identique pour les trois stratégies**, à chaque charge. La trieuse ne reste jamais inactive tant qu'un colis attend, et tous les colis ont la même durée de traitement : changer l'ordre de passage redistribue l'attente entre les colis sans la réduire (loi de conservation de Kleinrock).
- **À 80 %**, aucun colis n'attend assez longtemps pour vieillir : le vieillissement se comporte exactement comme la priorité stricte.
- **À 95 %**, le vieillissement conserve le séjour des express et réduit de 39 % le séjour maximal des colis économiques (81 s au lieu de 132 s).
- **En surcharge (110 %)**, la file d'entrée croît sans limite. La priorité stricte protège les express et les standards au prix d'une famine des économiques (jusqu'à 51 min). Le vieillissement, dont l'avance accordée aux express est bornée (60 s), se rapproche alors de la FIFO. Aucune stratégie d'ordonnancement ne compense un manque de capacité.

Reproduire les mesures :

```bash
./build/dev/comparer_strategies
```

## Compiler et tester

Prérequis : CMake 3.25 ou plus récent, Ninja et un compilateur C++20 avec `<format>` (GCC 13+, Clang 17+ ou MSVC 19.34+).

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
apps/          exécutables (comparaison des stratégies)
tests/         tests GoogleTest
cmake/         fonctions CMake (avertissements du compilateur)
```

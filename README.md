# Simulateur de tri de colis

[![CI](https://github.com/mamoudouhamadou/simulateur-tri/actions/workflows/ci.yml/badge.svg)](https://github.com/mamoudouhamadou/simulateur-tri/actions/workflows/ci.yml)

Simuler un centre de tri de colis (convoyeurs, files d'attente, priorités, sorties) afin de comparer des structures de données et des stratégies de tri, en mesurant leur complexité et leurs performances.

## Résultats principaux

- **Stratégies de file d'entrée** : à charge égale, le séjour moyen est identique pour toutes les stratégies (loi de conservation de Kleinrock) ; seule sa répartition change. À 95 % de charge, une priorité avec vieillissement réduit de 39 % l'attente maximale des colis économiques sans pénaliser les express.
- **Structures de données** : une table à adressage direct recherche une sortie 8 à 17 fois plus vite que `std::unordered_map` ; un tas binaire sur `std::vector` est 2,4 à 5,3 fois plus rapide que `std::set` pour la même complexité O(log n).
- **Optimisation mesurée** : après l'adoption des structures les plus rapides, l'effet sur la simulation complète reste indéterminé : la mesure avant/après était trop bruitée pour conclure. Un gain local important ne garantit pas un gain global mesurable (loi d'Amdahl).
- **Qualité** : 86 tests, simulation déterministe, compilation sans avertissement avec GCC, Clang et MSVC, tests sous AddressSanitizer et UndefinedBehaviorSanitizer en intégration continue.

## Stack

- C++20
- CMake (préréglages `CMakePresets.json`) et Ninja
- GoogleTest
- Google Benchmark
- AddressSanitizer et UndefinedBehaviorSanitizer
- GitHub Actions (Linux GCC et Clang, Windows MSVC)

## Modèle du domaine

| Élément | Rôle |
|---|---|
| `Colis` | Objet-valeur immuable : identifiant, destination, poids en grammes, priorité, instant d'arrivée |
| `CodeDestination` | Région de tri d'acheminement canadienne validée (ex. `G1V`) |
| `Priorite` | `Economique`, `Standard`, `Express` |
| `Convoyeur` | File FIFO de capacité bornée (tampon circulaire), avec une durée de transit |
| `PlanDeTri` | Table d'acheminement à adressage direct : destination → sortie, avec une sortie de rejet |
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

## Mesures de performance des structures de données

Chaque structure du noyau est mesurée avec Google Benchmark contre des structures concurrentes de même interface (`benchmarks/alternatives.hpp`), elles-mêmes vérifiées par des tests. Pour la table d'acheminement et la file du convoyeur, la structure initiale du projet a été remplacée par la plus rapide (voir « Adoption dans le noyau » plus bas). Temps CPU par opération, mode Release (`-O3`), GCC 15.2 sous Windows, processeur 4 cœurs à 2,2 GHz (cache L2 de 256 Kio par cœur, L3 de 6 Mio). Les valeurs absolues varient d'une exécution à l'autre selon la charge de la machine ; les rapports entre structures sont restés stables sur deux exécutions.

### Table d'acheminement : recherche d'une sortie

| Codes associés (n) | `unordered_map` (initiale) | `map` | vecteur trié | table directe (adoptée) |
|---|---|---|---|---|
| 8 | 59 ns | 32 ns | 35 ns | **4,5 ns** |
| 64 | 64 ns | 61 ns | 70 ns | **5,5 ns** |
| 512 | 82 ns | 107 ns | 88 ns | **5,7 ns** |
| 3 600 | 58 ns | 195 ns | 120 ns | **3,4 ns** |

- `map` et le vecteur trié croissent en O(log n) ; `unordered_map` reste constant en moyenne.
- La **table directe** (une case par code possible, 6 760 cases, 13,5 Kio) est 8 à 17 fois plus rapide que `unordered_map` : pas de hachage, pas de liste chaînée dans les alvéoles, et une table qui tient dans le cache. Elle exploite toutefois le format des codes canadiens, que les autres structures ignorent.

### File bornée du convoyeur : un dépôt et un retrait

| Colis en file (n) | `std::deque` (initiale) | tampon circulaire (adopté) | liste chaînée |
|---|---|---|---|
| 16 | 14,1 ns | **11,2 ns** | 75 ns |
| 4 096 | 13,1 ns | **9,8 ns** | 105 ns |
| 65 536 | 19,0 ns | **8,8 ns** | 127 ns |

- Les trois structures sont en O(1) ; seule la constante diffère.
- Le tampon circulaire (un tableau alloué une fois) est 1,3 à 2,2 fois plus rapide que `std::deque`, qui alloue et libère des blocs au fil des dépôts.
- La liste chaînée, avec une allocation par colis et des nœuds dispersés en mémoire, est 5 à 8 fois plus lente que `std::deque`.

### Échéancier : modèle « hold » (extraire le prochain événement, en planifier un nouveau)

| Événements en attente (n) | tas sur `std::vector` (noyau) | `std::priority_queue` | `std::set` |
|---|---|---|---|
| 64 | 98 ns | 80 ns | 433 ns |
| 4 096 | 161 ns | 222 ns | 851 ns |
| 262 144 | **816 ns** | 1 074 ns | 1 923 ns |

- Le tas binaire est 2,4 à 5,3 fois plus rapide que l'arbre rouge-noir (`std::set`), pour la même complexité O(log n) : un tableau contigu, sans allocation par événement.
- L'écart avec `std::priority_queue` (copie obligatoire de l'événement extrait) est faible et variable d'une exécution à l'autre.
- Le temps croît plus vite que log n à partir de 4 096 événements : un événement occupe 56 octets, si bien que 4 096 événements remplissent le cache L2 et 262 144 événements (14,7 Mio) dépassent le cache L3. Chaque niveau du tas devient alors un accès à la mémoire principale. La notation O ignore ce coût, que la mesure révèle.

### Simulation complète (charge de 95 %)

| Colis simulés (n) | FIFO | Priorité stricte | Vieillissement |
|---|---|---|---|
| 1 000 | 1,1 ms | 1,1 ms | 0,8 ms |
| 16 000 | 27 ms | 22 ms | 28 ms |
| 256 000 | 500 ms | 484 ms | 547 ms |

Google Benchmark ajuste ces mesures à une courbe en O(n log n) avec une erreur quadratique moyenne de 4 à 10 %, conformément à l'analyse (trois événements par colis, chacun en O(log n)). Le débit est d'environ 500 000 à 900 000 colis par seconde.

### Adoption dans le noyau

La table directe et le tampon circulaire ont remplacé `std::unordered_map` et `std::deque` dans `PlanDeTri` et `Convoyeur`, sans changer leur interface publique.

- **Comportement inchangé** : tous les tests passent, et la sortie de `comparer_strategies` (9 simulations de 20 000 colis) est identique ligne pour ligne avant et après.
- **Simulation complète : résultat non concluant.** Les deux versions ont été mesurées en alternance, trois fois chacune, sur une machine chargée par d'autres programmes. L'écart entre les médianes va de −30 % à +48 % selon la taille et la stratégie, dans les deux sens. Des benchmarks témoins, au code identique dans les deux versions, présentent un écart allant jusqu'à +81 %. Ces mesures ne permettent d'affirmer ni un gain, ni une perte, ni une absence d'effet.
- Un gain global faible reste plausible (loi d'Amdahl) : une recherche économise de l'ordre de 50 ns, alors que la simulation d'un colis coûte de l'ordre de 1 à 2 µs. Il s'agit d'une estimation tirée des mesures isolées, et non d'un profilage.
- Les deux structures sont conservées pour leurs garanties propres : opérations en temps constant dans le pire cas, sans allocation de mémoire après leur construction. L'échéancier et la file d'entrée peuvent, eux, allouer pendant la simulation. Un profilage sur une machine au repos serait nécessaire pour déterminer où se concentre le temps de calcul.

Reproduire les mesures (préréglage optimisé, qui active les benchmarks) :

```bash
cmake --preset release
```

```bash
cmake --build --preset release
```

```bash
./build/release/benchmarks/tri_benchmarks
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

| Préréglage | Usage |
|---|---|
| `dev` | Mode Debug, avertissements traités comme des erreurs |
| `release` | Mode optimisé, avec les benchmarks |
| `sanitizers` | `dev` instrumenté avec AddressSanitizer et UndefinedBehaviorSanitizer (GCC ou Clang, sous Linux) |

```bash
cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers
```

## Intégration continue

GitHub Actions compile et teste le projet à chaque poussée et à chaque demande de fusion :

- Linux, GCC 14 et Clang 18, avec les préréglages `dev` et `sanitizers` (4 combinaisons) ;
- Windows, MSVC, préréglage `dev` ;
- compilation des benchmarks en mode optimisé et exécution d'une itération de chacun, pour vérifier qu'ils fonctionnent (les temps d'une machine partagée ne servent pas de référence).

## Structure

```
include/tri/   en-têtes publics du domaine
src/           implémentations
apps/          exécutables (comparaison des stratégies)
benchmarks/    mesures Google Benchmark et structures concurrentes
tests/         tests GoogleTest
cmake/         fonctions CMake (avertissements, sanitizers)
.github/       intégration continue (GitHub Actions)
```

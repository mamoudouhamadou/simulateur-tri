# Architecture

## Organisation du code

Le code métier se trouve en entier dans une bibliothèque statique, `tri::noyau`, sans point d'entrée. Les tests, les mesures de performance et l'exécutable de simulation se lient à cette bibliothèque. Ainsi, le code testé est exactement celui qui est exécuté.

L'exigence C++20 est déclarée sur la cible (`target_compile_features`) et non par une variable globale : toute cible liée à `tri::noyau` en hérite. Les extensions du compilateur sont désactivées pour tout le projet (`-std=c++20` et non `-std=gnu++20`), afin que le code reste portable entre GCC, Clang et MSVC.

L'exécutable `comparer_strategies` (dossier `apps/`) compare les stratégies de file d'entrée sur un même flux de colis.

## Modèle du domaine

### Types forts

`IdColis` et `NumeroSortie` sont des structures qui enveloppent un entier. Passer l'un à la place de l'autre provoque une erreur de compilation, sans coût à l'exécution. Les comparaisons sont générées par `operator<=>` par défaut.

### Temps simulé

Une horloge dédiée, `HorlogeSimulee`, définit les types `Instant` et `Duree` à partir de `std::chrono`. Le temps ne provient jamais de l'horloge système : il n'avance qu'au rythme des événements traités, ce qui rend la simulation reproductible. Le typage interdit les opérations sans signification, comme additionner deux instants.

### `CodeDestination`

- Représentation : `std::array<char, 3>`, de taille fixe, sans allocation dynamique et trivialement copiable.
- Construction uniquement par `CodeDestination::depuis`, qui valide le format (lettre, chiffre, lettre) et les lettres exclues par Postes Canada. Un objet existant est donc toujours valide.
- Indice dense (`indice()`) : la formule `(lettre1 × 10 + chiffre) × 26 + lettre2` donne à chaque code un indice unique dans [0, 6 760). C'est un hachage parfait propre au format, utilisé par la table à adressage direct de `PlanDeTri`. Un test vérifie l'unicité sur les 3 600 codes valides.
- Clé et hachage (`cle()`, `std::hash`) : les trois caractères empaquetés dans un entier de 32 bits, pour les conteneurs génériques comparés dans les mesures de performance.

### `Colis`

- Objet-valeur immuable, validé à la construction : poids de 1 à 30 000 g, arrivée postérieure au début de la simulation.
- Poids en grammes entiers plutôt qu'en `double` : aucune erreur d'arrondi et des comparaisons exactes.
- `est_plus_urgent` définit l'ordre de traitement : priorité décroissante, puis arrivée croissante, puis identifiant croissant. Le dernier critère rend l'ordre total, donc la simulation déterministe. Il s'agit d'un ordre strict, utilisable par `std::sort` et par une file de priorité.

### `Convoyeur`

File FIFO de capacité bornée, implémentée avec un tampon circulaire (`TamponCirculaire<Colis>`) : un tableau alloué une seule fois à la construction, une tête et une taille. La position de fin « fait le tour » du tableau.

| Opération | Complexité |
|---|---|
| `deposer` (ajout en fin) | O(1) |
| `retirer` (retrait en tête) | O(1) |
| `prochain` (consultation) | O(1) |

- La capacité d'un convoyeur est fixe : toute sa mémoire est réservée à la construction, et ses opérations n'allouent plus ensuite.
- Le stockage est rempli au fil des premiers dépôts puis réutilisé par affectation : `Colis` n'a pas besoin de constructeur par défaut. Un élément retiré reste en mémoire jusqu'à la réutilisation de sa case, ce qui convient à une valeur légère.
- Un dépôt sur un convoyeur plein est refusé (`[[nodiscard]] bool`) : la décision (attendre, dévier) revient à l'appelant.
- Structure initiale : `std::deque`. Le tampon circulaire a été adopté après mesure (voir « Mesures de performance »).

### `PlanDeTri`

Table d'acheminement à adressage direct : un tableau de 6 760 entiers de 16 bits (13,5 Kio), indexé par `CodeDestination::indice()`. La valeur sentinelle 65 535 signifie « aucune association » ; le constructeur refuse donc 65 535 sorties ou plus.

| Opération | Complexité (pire cas) |
|---|---|
| `associer` | O(1) |
| `sortie_pour` | O(1) |
| `connait` | O(1) |

- Aucun calcul de hachage, aucune collision, aucune allocation après la construction ; la table tient dans le cache du processeur.
- Contreparties : la structure dépend du format des codes canadiens, et sa taille est fixe même si peu de codes sont associés.
- Un code inconnu est dirigé vers la sortie de rejet plutôt que de provoquer une erreur : un colis mal adressé ne doit pas arrêter le centre de tri.
- Structure initiale : `std::unordered_map` (O(1) en moyenne, O(n) dans le pire cas). La table directe a été adoptée après mesure (voir « Mesures de performance »).

## Simulation à événements discrets

### Principe

Le temps ne s'écoule pas en continu : la simulation extrait l'événement le plus proche, avance l'horloge jusqu'à son instant, puis le traite. Ce traitement peut planifier d'autres événements. Le coût d'une simulation dépend donc du nombre d'événements (trois par colis), et non de la durée simulée.

Parcours d'un colis :

```
arrivée → file d'entrée (stratégie) → trieuse → convoyeur de sa sortie → goulotte
                                         │
                                         └─ convoyeur plein → goulotte de rejet (débordement)
```

### Événements

| Événement | Effet |
|---|---|
| `ArriveeColis` | Le colis rejoint la file d'entrée ; la trieuse démarre si elle est libre |
| `FinTraitement` | Le colis est dirigé vers le convoyeur de sa sortie, ou déborde vers le rejet ; la trieuse prend le colis suivant |
| `FinTransit` | Le colis en tête du convoyeur atteint sa goulotte |

Les événements sont regroupés dans un `std::variant` et traités avec `std::visit`. Ce type somme n'exige ni allocation dynamique ni hiérarchie de classes virtuelles, et le compilateur signale tout type d'événement non traité.

Un `FinTransit` ne désigne qu'une sortie, et non un colis. Tous les colis d'un convoyeur ont la même durée de transit et y entrent dans l'ordre : ils en sortent donc dans le même ordre, et le colis concerné est toujours celui en tête de file.

### `Echeancier`

File de priorité des événements à venir, implémentée par un tas binaire minimal dans un `std::vector` (`std::ranges::push_heap` et `pop_heap`).

| Opération | Complexité |
|---|---|
| `planifier` | O(log n) |
| `extraire` | O(log n) |
| `prochain_instant` | O(1) |

- Ordre total : deux événements simultanés sont départagés par leur numéro de planification. Le premier planifié est traité en premier, ce qui rend la simulation déterministe.
- `std::priority_queue` n'expose son sommet qu'en référence constante : l'événement devrait être copié. Avec `pop_heap`, il est placé en fin de vecteur, d'où il est déplacé.

### Conservation des colis

À tout instant : colis arrivés = en attente + en traitement + en transit + livrés. Un test vérifie cet invariant après chacun des événements d'une simulation de 2 000 colis sous forte charge.

### `GenerateurColis`

Flux de colis pseudo-aléatoire, entièrement déterminé par une graine.

- Arrivées : intervalles de loi exponentielle (processus de Poisson), tirés par la méthode de l'inverse : `-moyenne × ln(1 - U)`.
- Destinations et poids : tirages uniformes ; priorités : tirage pondéré.
- Reproductibilité multiplateforme : le moteur `std::mt19937_64` est entièrement spécifié par la norme, mais l'algorithme des distributions standard (`std::uniform_int_distribution`, etc.) varie selon la bibliothèque. Les distributions sont donc écrites à la main : entier uniforme sans biais par rejet, réel uniforme sur 53 bits.

## Stratégies de file d'entrée

La file d'entrée décide quel colis la trieuse traite ensuite. La simulation reçoit sa stratégie à la construction (`std::unique_ptr<FileEntree>`, FIFO par défaut).

### Interface virtuelle plutôt que `std::variant`

Les événements forment un ensemble fermé, connu de la simulation : un `std::variant` convient. Les stratégies forment au contraire un ensemble ouvert : on doit pouvoir en ajouter une sans modifier la simulation. D'où une classe de base abstraite, `FileEntree`. L'appel virtuel n'a lieu qu'une fois par colis : son coût est négligeable. La copie et le déplacement sont supprimés dans la classe de base, pour empêcher toute troncature (*slicing*).

### Implémentations

| Stratégie | Structure | `ajouter` | `retirer` | Ordre de passage |
|---|---|---|---|---|
| `FileFifo` | `std::deque` | O(1) | O(1) | Ordre d'arrivée |
| `FilePrioritaire` | Tas binaire | O(log n) | O(log n) | `est_plus_urgent` : priorité, puis arrivée, puis identifiant |
| `FileAvecVieillissement` | Tas binaire | O(log n) | O(log n) | Échéance virtuelle croissante |

Les deux files à tas partagent un modèle de classe, `detail::FileEnTas<PlusUrgent>`. Le comparateur est un paramètre de modèle : il est connu à la compilation et peut être intégré en ligne (*inlining*).

### Vieillissement en temps constant

Le vieillissement fait gagner à un colis un niveau de priorité par pas d'attente. À l'instant t, sa priorité effective vaut `priorité + (t - arrivée) / pas`. Pour comparer deux colis au même instant t, t s'annule : il suffit de comparer leur **échéance virtuelle**, `arrivée - priorité × pas`, la plus petite passant en premier.

Cette échéance ne dépend pas du temps : l'ordre entre deux colis ne change jamais, et un tas ordinaire suffit. Sans cette propriété, il faudrait recalculer les priorités et reconstruire le tas à chaque extraction, en O(n).

Cas limites : un pas qui tend vers zéro donne la FIFO ; un pas qui tend vers l'infini donne la priorité stricte.

## Métriques

`analyser` calcule le temps de séjour (de l'arrivée à la goulotte) par priorité et pour l'ensemble des colis : nombre, moyenne, 95e centile et maximum, ainsi que le nombre de débordements.

Le centile utilise la méthode du rang le plus proche. Il est obtenu par `std::nth_element`, un algorithme de sélection en O(n) en moyenne, plutôt que par un tri complet en O(n log n) : seul le k-ième élément est utile.

## Mesures de performance

### Méthode

- Google Benchmark, compilé uniquement avec le préréglage `release` (option `TRI_BENCHMARKS`) : une mesure en mode Debug n'a pas de sens.
- Chaque structure du noyau est comparée à des structures concurrentes de même interface, regroupées dans `benchmarks/alternatives.hpp`. Les tests (`tests/test_alternatives.cpp`) vérifient qu'elles produisent exactement les mêmes résultats que la structure du noyau : une comparaison n'a de valeur que si le travail effectué est identique.
- Les données d'entrée (codes, décalages, colis) sont générées avant la boucle mesurée, avec une graine fixe.
- `benchmark::DoNotOptimize` reçoit une variable, et non un temporaire : le compilateur doit supposer qu'elle est lue, et ne peut donc pas supprimer le calcul mesuré.
- Plusieurs tailles d'entrée par structure ; Google Benchmark ajuste les temps à la complexité attendue (`Complexity`) et rapporte l'erreur de l'ajustement.

### Familles mesurées

| Benchmark | Structure du noyau | Concurrentes | Opération mesurée |
|---|---|---|---|
| `Plan/*` | table à adressage direct | `std::unordered_map` (structure initiale), `std::map`, vecteur trié | Recherche d'une sortie |
| `FileBornee/*` | tampon circulaire | `std::deque` (structure initiale), liste chaînée | Un dépôt et un retrait en régime établi |
| `Echeancier/*` | tas sur `std::vector` | `std::priority_queue`, `std::set` | Modèle « hold » : extraire, puis planifier |
| `Simulation/*` | — | trois stratégies de file d'entrée | Simulation complète de n colis |

Le modèle « hold » est la référence pour mesurer une file d'événements de simulation : la taille de l'échéancier reste constante, et chaque itération reproduit le cycle de la simulation.

### Enseignements

- **La complexité ne suffit pas à choisir.** Le tas binaire et `std::set` sont tous deux en O(log n), mais le tas est 2,4 à 5,3 fois plus rapide : un tableau contigu, sans allocation par élément.
- **La hiérarchie de la mémoire est visible.** Le coût d'une opération sur l'échéancier croît plus vite que log n quand les événements (56 octets chacun) dépassent le cache L2, puis le cache L3.
- **Une structure spécialisée bat une structure générique** quand le domaine le permet : la table à adressage direct exploite le format fixe des codes de destination.
- **Un gain local ne garantit pas un gain global mesurable** (loi d'Amdahl). La table directe et le tampon circulaire ont été adoptés dans le noyau. Sur la simulation complète, la mesure avant/après n'est pas concluante : l'écart entre les médianes va de −30 % à +48 %, et des benchmarks témoins au code identique varient davantage encore. Les deux structures sont conservées pour leur garantie O(1) dans le pire cas, sans allocation après leur construction. La répartition du temps de calcul reste à établir par un profilage.
- **Vérifier le comportement avant de mesurer la vitesse.** La simulation étant déterministe, la sortie de `comparer_strategies` est restée identique ligne pour ligne après le changement de structures.
- Les résultats chiffrés figurent dans le [README](../README.md#mesures-de-performance-des-structures-de-données).

## Qualité

- Avertissements stricts (`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow …` ou `/W4 /permissive-`), traités comme des erreurs dans le préréglage `dev`.
- Sanitizers (option `TRI_SANITIZERS`, préréglage `sanitizers`) :
  - AddressSanitizer détecte les accès mémoire invalides (débordement, utilisation après libération) et les fuites ;
  - UndefinedBehaviorSanitizer détecte les comportements indéfinis (débordement d'entier signé, décalage invalide…) ; avec `-fno-sanitize-recover=all`, le premier fait échouer le test ;
  - `_GLIBCXX_ASSERTIONS` active la vérification des bornes de la bibliothèque standard de GCC ;
  - les options sont appliquées à tout le projet, dépendances comprises, avant la création des cibles : GoogleTest est donc instrumenté lui aussi.
- Intégration continue (`.github/workflows/ci.yml`) : Linux GCC et Clang en `dev` et `sanitizers`, Windows MSVC, et une exécution rapide des benchmarks. Trois compilateurs détectent des erreurs différentes ; le code ne dépend d'aucune extension propre à l'un d'eux.
- GoogleTest et Google Benchmark téléchargés à une version figée et vérifiée par empreinte SHA-256 ; Google Benchmark est intégré comme dépendance `SYSTEM`, pour que nos avertissements stricts ne s'appliquent pas à son code.

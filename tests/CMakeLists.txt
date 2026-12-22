include(FetchContent)

# GoogleTest est téléchargé à la configuration, à une version figée
# et vérifiée par son empreinte SHA-256 (construction reproductible).
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# Sous MSVC : utiliser la même bibliothèque d'exécution que le projet.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(tri_tests
    test_alternatives.cpp
    test_code_destination.cpp
    test_colis.cpp
    test_convoyeur.cpp
    test_echeancier.cpp
    test_file_entree.cpp
    test_generateur.cpp
    test_metriques.cpp
    test_plan_de_tri.cpp
    test_simulation.cpp
    test_tampon_circulaire.cpp)

target_link_libraries(tri_tests PRIVATE tri::noyau GTest::gtest_main)
# Les structures concurrentes des benchmarks sont aussi testées.
target_include_directories(tri_tests PRIVATE ${PROJECT_SOURCE_DIR}/benchmarks)
tri_activer_avertissements(tri_tests)

# Chaque TEST() devient un test CTest distinct.
include(GoogleTest)
gtest_discover_tests(tri_tests)

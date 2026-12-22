include(FetchContent)

# Google Benchmark, à une version figée et vérifiée par son empreinte SHA-256.
FetchContent_Declare(googlebenchmark
    URL https://github.com/google/benchmark/archive/refs/tags/v1.9.4.tar.gz
    URL_HASH SHA256=b334658edd35efcf06a99d9be21e4e93e092bd5f95074c1673d5c8705d95c104
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    # SYSTEM : ses en-têtes sont inclus comme en-têtes système, nos
    # avertissements stricts ne s'appliquent pas à son code.
    SYSTEM)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(BENCHMARK_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_WERROR OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

add_executable(tri_benchmarks
    bm_echeancier.cpp
    bm_files_bornees.cpp
    bm_plan_de_tri.cpp
    bm_simulation.cpp)

target_include_directories(tri_benchmarks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tri_benchmarks PRIVATE tri::noyau benchmark::benchmark_main)
tri_activer_avertissements(tri_benchmarks)

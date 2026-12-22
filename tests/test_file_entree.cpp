#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include "fabriques.hpp"
#include "tri/file_entree.hpp"

using namespace std::chrono_literals;
using tri::FileAvecVieillissement;
using tri::FileEntree;
using tri::FileFifo;
using tri::FilePrioritaire;
using tri::Priorite;
using tri::test::un_colis;

namespace {

// Vide la file et retourne les identifiants dans l'ordre de sortie.
std::vector<std::uint64_t> vider(FileEntree& file) {
    std::vector<std::uint64_t> ordre;
    while (auto colis = file.retirer()) {
        ordre.push_back(colis->id().valeur);
    }
    return ordre;
}

using Ids = std::vector<std::uint64_t>;

}  // namespace

TEST(FileEntree, ChaqueStrategieCommenceVideEtRetireRien) {
    std::vector<std::unique_ptr<FileEntree>> files;
    files.push_back(std::make_unique<FileFifo>());
    files.push_back(std::make_unique<FilePrioritaire>());
    files.push_back(std::make_unique<FileAvecVieillissement>(10s));

    for (const auto& file : files) {
        EXPECT_TRUE(file->est_vide()) << file->nom();
        EXPECT_FALSE(file->retirer().has_value()) << file->nom();
    }
}

TEST(FileEntree, ChaqueStrategieANom) {
    EXPECT_EQ(FileFifo{}.nom(), "fifo");
    EXPECT_EQ(FilePrioritaire{}.nom(), "priorite");
    EXPECT_EQ(FileAvecVieillissement{10s}.nom(), "vieillissement");
}

TEST(FileFifo, IgnoreLaPriorite) {
    FileFifo file;
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Express, 10ms));
    file.ajouter(un_colis(3, Priorite::Standard, 20ms));

    EXPECT_EQ(file.taille(), 3U);
    EXPECT_EQ(vider(file), (Ids{1, 2, 3}));
}

TEST(FilePrioritaire, ServeLeColisLePlusUrgentDAbord) {
    FilePrioritaire file;
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Standard, 10ms));
    file.ajouter(un_colis(3, Priorite::Express, 20ms));
    file.ajouter(un_colis(4, Priorite::Standard, 5ms));

    // Express, puis les standards par ordre d'arrivée, puis l'économique.
    EXPECT_EQ(vider(file), (Ids{3, 4, 2, 1}));
}

TEST(FilePrioritaire, UnEconomiquePasseApresTousLesExpressMemeTresAnciens) {
    FilePrioritaire file;
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Express, 1'000'000ms));

    EXPECT_EQ(vider(file), (Ids{2, 1}));
}

TEST(FileAvecVieillissement, RefuseUnPasNulOuNegatif) {
    EXPECT_THROW(FileAvecVieillissement{0ms}, std::invalid_argument);
    EXPECT_THROW(FileAvecVieillissement{-1s}, std::invalid_argument);
}

TEST(FileAvecVieillissement, UnExpressRecentPasseDevantUnEconomiqueRecent) {
    // Pas de 10 s : l'express a 20 s d'avance (2 niveaux) sur l'économique.
    // Échéances virtuelles : économique 0 s, express 15 s - 20 s = -5 s.
    FileAvecVieillissement file(10s);
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Express, 15s));

    EXPECT_EQ(vider(file), (Ids{2, 1}));
}

TEST(FileAvecVieillissement, UnEconomiqueQuiAAssezAttenduPasseDevantUnExpress) {
    // Échéances virtuelles : économique 0 s, express 25 s - 20 s = 5 s.
    FileAvecVieillissement file(10s);
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Express, 25s));

    EXPECT_EQ(vider(file), (Ids{1, 2}));
}

TEST(FileAvecVieillissement, AEcheanceEgaleLaPrioriteLEmporte) {
    // Échéances virtuelles égales (0 s) : l'express, plus urgent, passe d'abord.
    FileAvecVieillissement file(10s);
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Express, 20s));

    EXPECT_EQ(vider(file), (Ids{2, 1}));
}

TEST(FileAvecVieillissement, AvecUnPasTresCourtSeComporteCommeUneFifo) {
    FileAvecVieillissement file(1ms);
    file.ajouter(un_colis(1, Priorite::Economique, 0ms));
    file.ajouter(un_colis(2, Priorite::Express, 10ms));
    file.ajouter(un_colis(3, Priorite::Standard, 20ms));

    EXPECT_EQ(vider(file), (Ids{1, 2, 3}));
}

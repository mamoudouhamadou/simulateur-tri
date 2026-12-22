#include <gtest/gtest.h>

#include <stdexcept>

#include "tri/plan_de_tri.hpp"

using tri::CodeDestination;
using tri::NumeroSortie;
using tri::PlanDeTri;

TEST(PlanDeTri, RefuseZeroSortie) {
    EXPECT_THROW(PlanDeTri(0, NumeroSortie{0}), std::invalid_argument);
}

TEST(PlanDeTri, RefuseUneSortieDeRejetInexistante) {
    EXPECT_THROW(PlanDeTri(4, NumeroSortie{4}), std::invalid_argument);
}

TEST(PlanDeTri, EnvoieUnCodeInconnuVersLeRejet) {
    const PlanDeTri plan(4, NumeroSortie{3});
    const auto code = CodeDestination::depuis("G1V");

    EXPECT_FALSE(plan.connait(code));
    EXPECT_EQ(plan.sortie_pour(code), NumeroSortie{3});
}

TEST(PlanDeTri, EnvoieUnCodeAssocieVersSaSortie) {
    PlanDeTri plan(4, NumeroSortie{3});
    plan.associer(CodeDestination::depuis("G1V"), NumeroSortie{0});
    plan.associer(CodeDestination::depuis("H2X"), NumeroSortie{1});

    EXPECT_EQ(plan.sortie_pour(CodeDestination::depuis("G1V")), NumeroSortie{0});
    EXPECT_EQ(plan.sortie_pour(CodeDestination::depuis("h2x")), NumeroSortie{1});
    EXPECT_EQ(plan.nombre_associations(), 2U);
}

TEST(PlanDeTri, UneNouvelleAssociationRemplaceLAncienne) {
    PlanDeTri plan(4, NumeroSortie{3});
    const auto code = CodeDestination::depuis("G1V");
    plan.associer(code, NumeroSortie{0});
    plan.associer(code, NumeroSortie{2});

    EXPECT_EQ(plan.sortie_pour(code), NumeroSortie{2});
    EXPECT_EQ(plan.nombre_associations(), 1U);
}

TEST(PlanDeTri, RefuseUneAssociationVersUneSortieInexistante) {
    PlanDeTri plan(4, NumeroSortie{3});

    EXPECT_THROW(plan.associer(CodeDestination::depuis("G1V"), NumeroSortie{4}),
                 std::out_of_range);
    EXPECT_EQ(plan.nombre_associations(), 0U);
}

TEST(PlanDeTri, RefuseLeNombreDeSortiesReservePourLaSentinelle) {
    EXPECT_THROW(PlanDeTri(65'535, NumeroSortie{0}), std::invalid_argument);
    EXPECT_NO_THROW(PlanDeTri(65'534, NumeroSortie{0}));
}

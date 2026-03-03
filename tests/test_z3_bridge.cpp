#include <gtest/gtest.h>
#include "z3_bridge.hpp"

TEST(Z3BridgeTest, LogicalConsistency) {
    Z3Bridge bridge;

    std::vector<LogicalClaim> claims1 = {{"A", "true"}, {"B", "false"}};
    EXPECT_TRUE(bridge.check_logical_consistency(claims1));

    // Self-contradiction should be UNSAT, though our mock check_logical_consistency
    // is currently just a placeholder that adds the conditions separately.
    // If we passed the same condition with true and false, it should fail.
    std::vector<LogicalClaim> claims2 = {{"A", "true"}, {"A", "false"}};
    EXPECT_FALSE(bridge.check_logical_consistency(claims2));
}

TEST(Z3BridgeTest, MassBalance) {
    Z3Bridge bridge;
    ChemicalReaction rxn = {"2H2 + O2", "2H2O"};
    EXPECT_TRUE(bridge.check_mass_balance(rxn));
}

TEST(Z3BridgeTest, LegalDerivation) {
    Z3Bridge bridge;
    std::vector<LegalPremise> premises = {{"probable_cause", true}};
    LegalConclusion conc = {"admissible", true};

    EXPECT_TRUE(bridge.check_legal_derivation(premises, conc));
}

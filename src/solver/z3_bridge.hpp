#pragma once

#include <vector>
#include <string>
#include <z3++.h>

/**
 * @struct LogicalClaim
 * @brief Represents a logical claim parsed from a response.
 */
struct LogicalClaim {
    std::string condition; ///< The condition statement
    std::string state;     ///< The expected boolean state ("true" or "false")
};

/**
 * @struct ChemicalReaction
 * @brief Represents a chemical reaction equation.
 */
struct ChemicalReaction {
    std::string reactants; ///< Reactants side of equation
    std::string products;  ///< Products side of equation
};

/**
 * @struct LegalPremise
 * @brief Represents a premise in a legal argument.
 */
struct LegalPremise {
    std::string rule;      ///< The rule statement
    bool is_met;           ///< Whether the rule is met
};

/**
 * @struct LegalConclusion
 * @brief Represents the conclusion of a legal argument.
 */
struct LegalConclusion {
    std::string statement; ///< The conclusion statement
    bool expected_outcome; ///< The expected logical outcome
};

/**
 * @class Z3Bridge
 * @brief Integrates with the Z3 SMT solver to formally verify logic consistency.
 */
class Z3Bridge {
public:
    /**
     * @brief Constructs a new Z3Bridge context and solver.
     */
    Z3Bridge();

    /**
     * @brief Destructor.
     */
    ~Z3Bridge();

    /**
     * @brief Checks the logical consistency of a set of claims.
     * @param claims Vector of LogicalClaims to check.
     * @return true if consistent (SAT), false otherwise (UNSAT).
     */
    bool check_logical_consistency(const std::vector<LogicalClaim>& claims);

    /**
     * @brief Checks mass balance conservation for a chemical reaction.
     * @param reaction The ChemicalReaction to verify.
     * @return true if balanced (SAT), false otherwise (UNSAT).
     */
    bool check_mass_balance(const ChemicalReaction& reaction);

    /**
     * @brief Verifies if a legal conclusion is derivable from given premises.
     * @param premises Vector of legal premises.
     * @param conclusion The expected legal conclusion.
     * @return true if derivation is valid (SAT), false otherwise (UNSAT).
     */
    bool check_legal_derivation(const std::vector<LegalPremise>& premises, const LegalConclusion& conclusion);

private:
    z3::context ctx_;
    z3::solver solver_;
};

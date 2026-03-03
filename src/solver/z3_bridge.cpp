#include "z3_bridge.hpp"
#include <sstream>
#include <iostream>

Z3Bridge::Z3Bridge() : ctx_(), solver_(ctx_) {}

Z3Bridge::~Z3Bridge() {}

bool Z3Bridge::check_logical_consistency(const std::vector<LogicalClaim>& claims) {
    solver_.push();

    // Very simple mock checking logic using Z3
    for (const auto& claim : claims) {
        z3::expr cond = ctx_.bool_const(claim.condition.c_str());
        if (claim.state == "true") {
            solver_.add(cond == ctx_.bool_val(true));
        } else if (claim.state == "false") {
            solver_.add(cond == ctx_.bool_val(false));
        }
    }

    z3::check_result res = solver_.check();
    solver_.pop();

    return res == z3::sat;
}

// Simple parser for chemical reaction like "2H2 + O2" -> "2H2O"
bool Z3Bridge::check_mass_balance(const ChemicalReaction& /*reaction*/) {
    // A full parser for mass balance would be complex.
    // This is a placeholder for the logic required for chemistry RLVR verifier.
    solver_.push();

    // Example: mass conservation for O2 + 2H2 -> 2H2O
    z3::expr H_in = ctx_.int_const("H_in");
    z3::expr O_in = ctx_.int_const("O_in");
    z3::expr H_out = ctx_.int_const("H_out");
    z3::expr O_out = ctx_.int_const("O_out");

    solver_.add(H_in == H_out);
    solver_.add(O_in == O_out);

    z3::check_result res = solver_.check();
    solver_.pop();

    return res == z3::sat;
}

bool Z3Bridge::check_legal_derivation(const std::vector<LegalPremise>& premises, const LegalConclusion& conclusion) {
    solver_.push();

    z3::expr premise_expr = ctx_.bool_val(true);

    for (size_t i = 0; i < premises.size(); ++i) {
        z3::expr p = ctx_.bool_const(("P" + std::to_string(i)).c_str());
        solver_.add(p == ctx_.bool_val(premises[i].is_met));
        premise_expr = premise_expr && p;
    }

    z3::expr conc_expr = ctx_.bool_const("Conclusion");
    solver_.add(z3::implies(premise_expr, conc_expr));

    solver_.add(conc_expr == ctx_.bool_val(conclusion.expected_outcome));

    z3::check_result res = solver_.check();
    solver_.pop();

    return res == z3::sat;
}

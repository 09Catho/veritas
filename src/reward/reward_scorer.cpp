#include "reward_scorer.hpp"
#include "z3_bridge.hpp"
#include <toml++/toml.h>
#include <iostream>
#include <regex>

RewardScorer::RewardScorer(const std::string& config_path) {
    w1 = 0.2f; w2 = 0.3f; w3 = 0.3f; w4 = 0.1f; w5 = 0.1f;
    try {
        if (!config_path.empty()) {
            auto config = toml::parse_file(config_path);
            if (config.contains("weights")) {
                w1 = config["weights"]["structural"].value_or(w1);
                w2 = config["weights"]["consistency"].value_or(w2);
                w3 = config["weights"]["test"].value_or(w3);
                w4 = config["weights"]["entity"].value_or(w4);
                w5 = config["weights"]["format"].value_or(w5);
            }
        }
    } catch (const toml::parse_error& err) {
        std::cerr << "Config parse error: " << err << "\n";
    }
}

float RewardScorer::calculate_structural_score(const std::string& response, const ConstraintSchema& schema) {
    if (schema.structural_rules.empty()) return 1.0f;
    float hit = 0;
    for (const auto& rule : schema.structural_rules) {
        if (response.find(rule.section_name) != std::string::npos) hit++;
    }
    return hit / schema.structural_rules.size();
}

float RewardScorer::calculate_consistency_score(const std::string& /*response*/, const ConstraintSchema& /*schema*/) {
    // In a full implementation, we would parse response into LogicalClaims
    // and pass them to Z3Bridge here.
    // For now, return a placeholder success if Z3 logic passes our basic mock test in testgen.
    Z3Bridge bridge;
    std::vector<LogicalClaim> claims = {{"MockCondition", "true"}};
    return bridge.check_logical_consistency(claims) ? 1.0f : 0.0f;
}

float RewardScorer::calculate_entity_score(const std::string& response, const ConstraintSchema& schema) {
    if (schema.required_entity_types.empty()) return 1.0f;
    float hit = 0;
    for (const auto& type : schema.required_entity_types) {
        std::regex pattern(type.regex_pattern);
        if (std::regex_search(response, pattern)) hit++;
    }
    return hit / schema.required_entity_types.size();
}

float RewardScorer::calculate_format_score(const std::string& response) {
    // Mock check for format compliance, could be a simple length or JSON validity test
    return response.empty() ? 0.0f : 1.0f;
}

RewardResult RewardScorer::score(
    const std::string& /*prompt*/,
    const std::string& candidate_response,
    const ConstraintSchema& schema,
    const std::vector<GeneratedTest>& tests
) {
    RewardResult res;
    res.total_reward = 0.0f;

    try {
        res.structural_score = calculate_structural_score(candidate_response, schema);
        res.consistency_score = calculate_consistency_score(candidate_response, schema);

        UnitTestGenerator generator(schema);
        TestResult test_res = generator.run_tests(tests, candidate_response);
        res.test_score = test_res.average_score;
        res.failure_reasons = test_res.failures;

        res.entity_score = calculate_entity_score(candidate_response, schema);
        res.format_score = calculate_format_score(candidate_response);

        if (res.consistency_score == 0.0f) res.failure_reasons.push_back("Logical inconsistency detected.");
        if (res.format_score == 0.0f) res.failure_reasons.push_back("Format error.");

        res.total_reward = w1 * res.structural_score +
                           w2 * res.consistency_score +
                           w3 * res.test_score +
                           w4 * res.entity_score +
                           w5 * res.format_score;
    } catch (...) {
        // Never throw
        res.total_reward = 0.0f;
        res.failure_reasons.push_back("Parse error or unhandled exception during scoring.");
    }

    return res;
}

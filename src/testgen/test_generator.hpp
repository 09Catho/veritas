#pragma once

#include "schema.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <set>

/**
 * @struct GeneratedTest
 * @brief Represents a single domain-specific unit test.
 */
struct GeneratedTest {
    std::string test_name;          ///< Name of the test
    std::string test_type;          ///< Type of test (e.g. citation_validity, mass_balance, drug_interaction)
    std::string target_pattern;     ///< Optional regex pattern or target string for the test
    float expected_score_weight;    ///< Weight of the score [0.0, 1.0]
};

/**
 * @struct TestResult
 * @brief Represents the outcome of running a suite of generated tests.
 */
struct TestResult {
    float average_score;                   ///< Mean score of all tests [0.0, 1.0]
    std::vector<std::string> failures;     ///< List of failure reasons
};

/**
 * @class UnitTestGenerator
 * @brief Automatically generates and runs unit tests for model candidate responses based on a ConstraintSchema.
 */
class UnitTestGenerator {
public:
    /**
     * @brief Constructs a new UnitTestGenerator.
     * @param schema The ConstraintSchema inferred for the domain.
     */
    explicit UnitTestGenerator(const ConstraintSchema& schema);

    /**
     * @brief Generates a suite of tests for a specific prompt and ideal response pair.
     * @param prompt The original prompt string.
     * @param ideal_response The ideal response string to base assertions on.
     * @return std::vector<GeneratedTest> List of generated tests.
     */
    std::vector<GeneratedTest> generate_tests(
        const std::string& prompt,
        const std::string& ideal_response
    );

    /**
     * @brief Runs a suite of tests against a candidate response.
     * @param tests The generated test suite to run.
     * @param candidate_response The model-generated text to verify.
     * @return TestResult The result of running the test suite.
     */
    TestResult run_tests(
        const std::vector<GeneratedTest>& tests,
        const std::string& candidate_response
    );

private:
    ConstraintSchema schema_;

    // In-memory reference tables
    std::vector<std::pair<std::string, std::string>> drug_interactions_;
    std::unordered_map<std::string, float> thermodynamic_dg_;
    std::unordered_map<std::string, std::pair<std::string, std::string>> gene_disease_;

    void load_reference_tables();

    float run_citation_test(const GeneratedTest& test, const std::string& candidate);
    float run_structural_test(const GeneratedTest& test, const std::string& candidate);
    float run_mass_balance_test(const GeneratedTest& test, const std::string& candidate);
    float run_drug_interaction_test(const GeneratedTest& test, const std::string& candidate);
    float run_taxonomy_test(const GeneratedTest& test, const std::string& candidate);

    std::vector<std::string> extract_words(const std::string& text);
};

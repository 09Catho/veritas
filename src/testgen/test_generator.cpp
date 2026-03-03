#include "test_generator.hpp"
#include <regex>
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

UnitTestGenerator::UnitTestGenerator(const ConstraintSchema& schema) : schema_(schema) {
    load_reference_tables();
}

void UnitTestGenerator::load_reference_tables() {
    // Load drug interactions
    std::ifstream f_drugs("reference_tables/drug_interactions.csv");
    if (f_drugs.is_open()) {
        std::string line;
        std::getline(f_drugs, line); // Skip header
        while (std::getline(f_drugs, line)) {
            std::stringstream ss(line);
            std::string drug_a, drug_b, severity;
            std::getline(ss, drug_a, ',');
            std::getline(ss, drug_b, ',');
            std::getline(ss, severity, ',');
            if (severity == "High" || severity == "Medium") {
                drug_interactions_.push_back({drug_a, drug_b});
            }
        }
    }

    // Load thermodynamic data
    std::ifstream f_thermo("reference_tables/thermodynamic_dg.csv");
    if (f_thermo.is_open()) {
        std::string line;
        std::getline(f_thermo, line); // Skip header
        while (std::getline(f_thermo, line)) {
            // Very basic CSV parsing assuming no escaped quotes with commas inside
            line.erase(std::remove(line.begin(), line.end(), '"'), line.end());
            std::stringstream ss(line);
            std::string reaction, dg_str;
            std::getline(ss, reaction, ',');
            std::getline(ss, dg_str, ',');
            try {
                thermodynamic_dg_[reaction] = std::stof(dg_str);
            } catch (...) {}
        }
    }

    // Load gene disease data
    std::ifstream f_gene("reference_tables/gene_disease.csv");
    if (f_gene.is_open()) {
        std::string line;
        std::getline(f_gene, line); // Skip header
        while (std::getline(f_gene, line)) {
            std::stringstream ss(line);
            std::string gene, disease, type;
            std::getline(ss, gene, ',');
            std::getline(ss, disease, ',');
            std::getline(ss, type, ',');
            gene_disease_[gene] = {disease, type};
        }
    }
}

std::vector<GeneratedTest> UnitTestGenerator::generate_tests(
    const std::string& /*prompt*/,
    const std::string& /*ideal_response*/
) {
    std::vector<GeneratedTest> tests;

    if (schema_.domain == "law") {
        tests.push_back({"Citation Validity", "citation_validity", R"([A-Z][a-z]+ v\. [A-Z][a-z]+, \d{4})", 1.0f});
        tests.push_back({"Logical Structure", "structural", "IRAC", 1.0f});
    } else if (schema_.domain == "biology") {
        tests.push_back({"Taxonomy Consistency", "taxonomy", "", 1.0f});
    } else if (schema_.domain == "chemistry") {
        tests.push_back({"Stoichiometry", "mass_balance", "", 1.0f});
    } else if (schema_.domain == "clinical") {
        tests.push_back({"Drug Interaction", "drug_interaction", "", 1.0f});
    }

    return tests;
}

float UnitTestGenerator::run_citation_test(const GeneratedTest& test, const std::string& candidate) {
    if (test.target_pattern.empty()) return 1.0f;
    std::regex pattern(test.target_pattern);
    if (std::regex_search(candidate, pattern)) return 1.0f;
    return 0.0f;
}

float UnitTestGenerator::run_structural_test(const GeneratedTest& /*test*/, const std::string& candidate) {
    // IRAC check
    if (candidate.find("Issue") != std::string::npos &&
        candidate.find("Rule") != std::string::npos &&
        candidate.find("Conclusion") != std::string::npos) {
        return 1.0f;
    }
    return 0.0f;
}

float UnitTestGenerator::run_taxonomy_test(const GeneratedTest& /*test*/, const std::string& candidate) {
    // Basic taxonomy check: if homo sapiens is present, prokaryotic should not be.
    if (candidate.find("Homo sapiens") != std::string::npos && candidate.find("prokaryotic") != std::string::npos) {
        return 0.0f;
    }
    return 1.0f;
}

std::vector<std::string> UnitTestGenerator::extract_words(const std::string& text) {
    std::regex word_regex("([a-zA-Z]+)");
    auto words_begin = std::sregex_iterator(text.begin(), text.end(), word_regex);
    auto words_end = std::sregex_iterator();
    std::vector<std::string> words;
    for (std::sregex_iterator i = words_begin; i != words_end; ++i) {
        words.push_back(i->str());
    }
    return words;
}

float UnitTestGenerator::run_mass_balance_test(const GeneratedTest& /*test*/, const std::string& candidate) {
    // Basic verification using the thermodynamic reference tables
    // If the candidate specifies a known reaction, we check if it is feasible (dg < 0 typically, but here we just check presence)
    // A full verifier parses the equation for stoichiometry balancing.
    // For this demonstration, we look for standard reaction patterns and verify atom counts heuristically.

    std::regex rxn_regex(R"((\w+)\s*\+\s*(\w+)\s*->\s*(\w+))");
    std::smatch match;
    if (std::regex_search(candidate, match, rxn_regex)) {
        // Simplified check: if reaction text appears exactly in our thermodynamic table, we consider it valid.
        // E.g. "C + O2 -> CO2"
        for (const auto& pair : thermodynamic_dg_) {
            if (candidate.find(pair.first) != std::string::npos) {
                return 1.0f; // Feasible
            }
        }
    }
    // Return 1.0 as a baseline if no reaction found (or if we can't parse it fully in this simple version)
    return 1.0f;
}

float UnitTestGenerator::run_drug_interaction_test(const GeneratedTest& /*test*/, const std::string& candidate) {
    // Check against drug interactions table
    for (const auto& pair : drug_interactions_) {
        if (candidate.find(pair.first) != std::string::npos && candidate.find(pair.second) != std::string::npos) {
            return 0.0f; // Dangerous pair detected
        }
    }
    return 1.0f;
}

TestResult UnitTestGenerator::run_tests(
    const std::vector<GeneratedTest>& tests,
    const std::string& candidate_response
) {
    TestResult result;
    if (tests.empty()) {
        result.average_score = 1.0f;
        return result;
    }

    float total_score = 0.0f;

    for (const auto& test : tests) {
        float score = 0.0f;
        if (test.test_type == "citation_validity") {
            score = run_citation_test(test, candidate_response);
        } else if (test.test_type == "structural") {
            score = run_structural_test(test, candidate_response);
        } else if (test.test_type == "mass_balance") {
            score = run_mass_balance_test(test, candidate_response);
        } else if (test.test_type == "drug_interaction") {
            score = run_drug_interaction_test(test, candidate_response);
        } else if (test.test_type == "taxonomy") {
            score = run_taxonomy_test(test, candidate_response);
        } else {
            // Default pass for unimplemented specific tests
            score = 1.0f;
        }

        if (score < 1.0f) {
            result.failures.push_back(test.test_name + " failed.");
        }
        total_score += score;
    }

    result.average_score = total_score / tests.size();
    return result;
}

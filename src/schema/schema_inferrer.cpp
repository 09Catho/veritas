#include "schema_inferrer.hpp"
#include <fstream>
#include <filesystem>
#include <regex>
#include <cmath>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
namespace fs = std::filesystem;

SchemaInferrer::SchemaInferrer() {}

float SchemaInferrer::calculate_mean(const std::vector<size_t>& lengths) {
    if (lengths.empty()) return 0.0f;
    float sum = 0.0f;
    for (size_t l : lengths) sum += l;
    return sum / lengths.size();
}

float SchemaInferrer::calculate_stddev(const std::vector<size_t>& lengths, float mean) {
    if (lengths.size() <= 1) return 0.0f;
    float sum_sq_diff = 0.0f;
    for (size_t l : lengths) {
        sum_sq_diff += (l - mean) * (l - mean);
    }
    return std::sqrt(sum_sq_diff / lengths.size());
}

void SchemaInferrer::process_law_corpus(ConstraintSchema& schema, const std::string& ideal_response) {
    schema.domain = "law";
    // Setup entities if empty
    if (schema.required_entity_types.empty()) {
        schema.required_entity_types.push_back({"case_citation", R"([A-Z][a-z]+ v\. [A-Z][a-z]+, \d{4})"});
        schema.required_entity_types.push_back({"statute_reference", R"(§ \d+\([a-z]\)\(\d\))"});
    }
    // Setup structural rules
    if (schema.structural_rules.empty()) {
        schema.structural_rules.push_back({"Issue", true});
        schema.structural_rules.push_back({"Rule", true});
        schema.structural_rules.push_back({"Application", true});
        schema.structural_rules.push_back({"Conclusion", true});
    }

    // Count citations roughly
    std::regex cite_regex(R"([A-Z][a-z]+ v\. [A-Z][a-z]+, \d{4})");
    auto words_begin = std::sregex_iterator(ideal_response.begin(), ideal_response.end(), cite_regex);
    auto words_end = std::sregex_iterator();
    int cite_count = std::distance(words_begin, words_end);
    float density = (float)cite_count / ideal_response.length();

    // Simple running average approximation or minimum bound update
    if (schema.min_citation_density == 0.0f || density < schema.min_citation_density) {
        if (density > 0) schema.min_citation_density = density;
    }
}

void SchemaInferrer::process_bio_corpus(ConstraintSchema& schema, const std::string& /*ideal_response*/) {
    schema.domain = "biology";
    if (schema.required_entity_types.empty()) {
        schema.required_entity_types.push_back({"gene_name", R"([A-Z0-9]+)"});
        schema.required_entity_types.push_back({"organism_taxonomy", R"([A-Z][a-z]+ [a-z]+)"});
    }
}

void SchemaInferrer::process_chem_corpus(ConstraintSchema& schema, const std::string& /*ideal_response*/) {
    schema.domain = "chemistry";
    if (schema.required_entity_types.empty()) {
        schema.required_entity_types.push_back({"molecular_formula", R"([A-Z][a-z]?\d*)"});
        schema.required_entity_types.push_back({"reaction_arrow", R"(->)"});
    }
}

void SchemaInferrer::process_clinical_corpus(ConstraintSchema& schema, const std::string& /*ideal_response*/) {
    schema.domain = "clinical";
    if (schema.required_entity_types.empty()) {
        schema.required_entity_types.push_back({"drug_name", R"([A-Z][a-z]+)"});
        schema.required_entity_types.push_back({"icd10_code", R"([A-Z]\d{2}\.\d{1,2})"});
    }
    if (schema.structural_rules.empty()) {
        schema.structural_rules.push_back({"Subjective", true});
        schema.structural_rules.push_back({"Objective", true});
        schema.structural_rules.push_back({"Assessment", true});
        schema.structural_rules.push_back({"Plan", true});
    }
}

ConstraintSchema SchemaInferrer::infer_from_corpus(const std::string& corpus_dir) {
    ConstraintSchema schema;
    schema.min_citation_density = 0.0f;
    std::vector<size_t> lengths;

    if (!fs::exists(corpus_dir) || !fs::is_directory(corpus_dir)) {
        std::cerr << "Corpus directory does not exist: " << corpus_dir << std::endl;
        return schema;
    }

    for (const auto& entry : fs::directory_iterator(corpus_dir)) {
        if (entry.path().extension() == ".jsonl" || entry.path().extension() == ".json") {
            std::ifstream file(entry.path());
            std::string line;
            while (std::getline(file, line)) {
                if (line.empty()) continue;
                try {
                    auto j = json::parse(line);
                    std::string ideal = j.value("ideal_response", "");
                    std::string domain = j.value("domain", "");
                    lengths.push_back(ideal.length());

                    if (domain == "law") process_law_corpus(schema, ideal);
                    else if (domain == "biology") process_bio_corpus(schema, ideal);
                    else if (domain == "chemistry") process_chem_corpus(schema, ideal);
                    else if (domain == "clinical") process_clinical_corpus(schema, ideal);
                    else schema.domain = domain;
                } catch (const json::exception& e) {
                    std::cerr << "JSON parse error: " << e.what() << std::endl;
                }
            }
        }
    }

    schema.expected_response_length_mean = calculate_mean(lengths);
    schema.expected_response_length_stddev = calculate_stddev(lengths, schema.expected_response_length_mean);

    return schema;
}

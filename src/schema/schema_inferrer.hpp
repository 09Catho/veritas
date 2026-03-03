#pragma once

#include "schema.hpp"
#include <string>

/**
 * @class SchemaInferrer
 * @brief Infers a formal constraint schema from a corpus of ideal domain-specific responses.
 */
class SchemaInferrer {
public:
    /**
     * @brief Constructs a new SchemaInferrer.
     */
    SchemaInferrer();

    /**
     * @brief Infers a ConstraintSchema by processing JSONL files in the provided corpus directory.
     * @param corpus_dir Directory containing the JSONL training examples.
     * @return ConstraintSchema The inferred schema.
     */
    ConstraintSchema infer_from_corpus(const std::string& corpus_dir);

private:
    void process_law_corpus(ConstraintSchema& schema, const std::string& ideal_response);
    void process_bio_corpus(ConstraintSchema& schema, const std::string& ideal_response);
    void process_chem_corpus(ConstraintSchema& schema, const std::string& ideal_response);
    void process_clinical_corpus(ConstraintSchema& schema, const std::string& ideal_response);

    float calculate_mean(const std::vector<size_t>& lengths);
    float calculate_stddev(const std::vector<size_t>& lengths, float mean);
};

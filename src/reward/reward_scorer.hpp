#pragma once

#include "schema.hpp"
#include "test_generator.hpp"
#include <string>
#include <vector>

/**
 * @struct RewardResult
 * @brief Encapsulates the multi-dimensional reward scores.
 */
struct RewardResult {
    float total_reward;                     ///< The final aggregate reward score
    float structural_score;                 ///< Score based on structural compliance
    float consistency_score;                ///< Score based on logical consistency (Z3)
    float test_score;                       ///< Score based on unit tests passed
    float entity_score;                     ///< Score based on required entity presence
    float format_score;                     ///< Score based on format compliance
    std::vector<std::string> failure_reasons; ///< List of failure reasons for penalization
};

/**
 * @class RewardScorer
 * @brief Computes the final composite reward signal combining verifier scores.
 */
class RewardScorer {
public:
    /**
     * @brief Constructs a new RewardScorer.
     * @param config_path Path to the TOML configuration file specifying weights.
     */
    explicit RewardScorer(const std::string& config_path);

    /**
     * @brief Scores a candidate response based on multiple dimensions.
     * @param prompt The original prompt.
     * @param candidate_response The model-generated response.
     * @param schema The inferred domain ConstraintSchema.
     * @param tests The suite of GeneratedTests.
     * @return RewardResult The composite evaluation results.
     */
    RewardResult score(
        const std::string& prompt,
        const std::string& candidate_response,
        const ConstraintSchema& schema,
        const std::vector<GeneratedTest>& tests
    );

private:
    float w1, w2, w3, w4, w5;

    float calculate_structural_score(const std::string& response, const ConstraintSchema& schema);
    float calculate_consistency_score(const std::string& response, const ConstraintSchema& schema);
    float calculate_entity_score(const std::string& response, const ConstraintSchema& schema);
    float calculate_format_score(const std::string& response);
};

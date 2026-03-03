#pragma once

#include <string>
#include <vector>

/**
 * @struct EntityPattern
 * @brief Represents a named entity type and its matching regex pattern.
 */
struct EntityPattern {
    std::string entity_type;        ///< Name of the entity type (e.g., "drug_name")
    std::string regex_pattern;      ///< Regex pattern to identify the entity
};

/**
 * @struct StructuralRule
 * @brief Represents a structural constraint for a response section.
 */
struct StructuralRule {
    std::string section_name;       ///< Name of the required section (e.g., "Issue")
    bool is_required;               ///< Whether the section is strictly required
};

/**
 * @struct ConsistencyRule
 * @brief Represents a logical consistency rule to enforce on entities.
 */
struct ConsistencyRule {
    std::string rule_type;          ///< Type of rule (e.g., "mutually_exclusive")
    std::string target_entity;      ///< The entity the rule applies to
};

/**
 * @struct ConstraintSchema
 * @brief The formalized schema defining constraints for a specific domain.
 */
struct ConstraintSchema {
    std::string domain;                                 ///< The domain of the schema (e.g., "law", "biology")
    std::vector<EntityPattern> required_entity_types;   ///< List of required entities
    std::vector<StructuralRule> structural_rules;       ///< List of structural rules
    std::vector<ConsistencyRule> consistency_rules;     ///< List of consistency rules
    float min_citation_density;                         ///< Minimum citation density expected
    float expected_response_length_mean;                ///< Expected mean length of responses
    float expected_response_length_stddev;              ///< Expected standard deviation of response lengths
};

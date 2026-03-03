#include <gtest/gtest.h>
#include "reward_scorer.hpp"
#include <fstream>
#include <filesystem>

TEST(RewardScorerTest, ValidLawResponse) {
    ConstraintSchema schema;
    schema.domain = "law";
    schema.structural_rules.push_back({"Issue", true});
    schema.required_entity_types.push_back({"case_citation", R"([A-Z][a-z]+ v\. [A-Z][a-z]+, \d{4})"});

    UnitTestGenerator generator(schema);
    std::vector<GeneratedTest> tests = generator.generate_tests("Prompt", "Ideal");

    RewardScorer scorer(""); // Empty config

    std::string candidate = "Issue: Did the officer ... Rule: Under Roe v. Wade, 1973 ... Application: Here ... Conclusion: Therefore ...";
    RewardResult res = scorer.score("Prompt", candidate, schema, tests);

    EXPECT_GT(res.total_reward, 0.0f);
    EXPECT_EQ(res.structural_score, 1.0f); // "Issue" is present
    EXPECT_EQ(res.entity_score, 1.0f); // Citation matched
    EXPECT_EQ(res.format_score, 1.0f);
    EXPECT_EQ(res.consistency_score, 1.0f);
    EXPECT_TRUE(res.failure_reasons.empty());
}

TEST(RewardScorerTest, InvalidLawResponse) {
    ConstraintSchema schema;
    schema.domain = "law";
    schema.structural_rules.push_back({"Issue", true});

    UnitTestGenerator generator(schema);
    std::vector<GeneratedTest> tests = generator.generate_tests("Prompt", "Ideal");

    RewardScorer scorer("");

    std::string candidate = "Just an answer without structure.";
    RewardResult res = scorer.score("Prompt", candidate, schema, tests);

    EXPECT_EQ(res.structural_score, 0.0f);
    EXPECT_FALSE(res.failure_reasons.empty());
}

TEST(RewardScorerTest, InvalidFormatScore) {
    ConstraintSchema schema;
    RewardScorer scorer("");
    RewardResult res = scorer.score("Prompt", "", schema, {});
    EXPECT_EQ(res.format_score, 0.0f);
}

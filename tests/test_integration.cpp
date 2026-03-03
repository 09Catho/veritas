#include <gtest/gtest.h>
#include "schema_inferrer.hpp"
#include "test_generator.hpp"
#include "reward_scorer.hpp"
#include "z3_bridge.hpp"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

class IntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        fs::create_directories("test_integration_data/law");
        std::ofstream law_file("test_integration_data/law/examples.jsonl");
        law_file << "{\"prompt\": \"Is evidence admissible?\", \"ideal_response\": \"Issue: Whether evidence is admissible. Rule: Under Mapp v. Ohio, 1961, exclusionary rule applies. Application: The officer had no warrant. Conclusion: Evidence is inadmissible.\", \"domain\": \"law\"}\n";
        law_file.close();
    }

    void TearDown() override {
        fs::remove_all("test_integration_data");
    }
};

TEST_F(IntegrationTest, FullPipeline) {
    // 1. Schema Inference
    SchemaInferrer inferrer;
    ConstraintSchema schema = inferrer.infer_from_corpus("test_integration_data/law");

    EXPECT_EQ(schema.domain, "law");
    EXPECT_GT(schema.required_entity_types.size(), 0);

    // 2. Test Generation
    UnitTestGenerator generator(schema);
    std::vector<GeneratedTest> tests = generator.generate_tests("Is evidence admissible?", "Issue: ... Rule: ...");

    EXPECT_GT(tests.size(), 0);

    // 3. Score
    RewardScorer scorer("");
    std::string candidate = "Issue: Admissibility. Rule: Under Terry v. Ohio, 1968, stop and frisk is allowed. Application: Officer had reasonable suspicion. Conclusion: Admissible. § 123(a)(2)";

    RewardResult res = scorer.score("Is evidence admissible?", candidate, schema, tests);

    EXPECT_GT(res.total_reward, 0.0f);
    EXPECT_EQ(res.format_score, 1.0f);
    EXPECT_EQ(res.structural_score, 1.0f);

    // In our tests, statute_reference is also an entity type if inferred. Ensure we give it.
    EXPECT_GT(res.entity_score, 0.0f);

    // Mock Z3 test
    Z3Bridge bridge;
    std::vector<LogicalClaim> claims = {{"MockCondition", "true"}};
    EXPECT_TRUE(bridge.check_logical_consistency(claims));
}

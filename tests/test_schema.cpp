#include <gtest/gtest.h>
#include "schema_inferrer.hpp"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

class SchemaTest : public ::testing::Test {
protected:
    void SetUp() override {
        fs::create_directories("test_data/law");
        std::ofstream law_file("test_data/law/examples.jsonl");
        law_file << "{\"prompt\": \"Test law prompt\", \"ideal_response\": \"Issue: Whether ... Rule: Under Roe v. Wade, 1973 ... Application: Here ... Conclusion: Therefore ...\", \"domain\": \"law\"}\n";
        law_file.close();
    }

    void TearDown() override {
        fs::remove_all("test_data");
    }
};

TEST_F(SchemaTest, LawSchemaInference) {
    SchemaInferrer inferrer;
    ConstraintSchema schema = inferrer.infer_from_corpus("test_data/law");

    EXPECT_EQ(schema.domain, "law");
    EXPECT_FALSE(schema.required_entity_types.empty());
    EXPECT_EQ(schema.required_entity_types[0].entity_type, "case_citation");
    EXPECT_FALSE(schema.structural_rules.empty());
    EXPECT_EQ(schema.structural_rules[0].section_name, "Issue");
    EXPECT_GT(schema.expected_response_length_mean, 0.0f);
}

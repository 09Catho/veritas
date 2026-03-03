#include <benchmark/benchmark.h>
#include "schema_inferrer.hpp"
#include "z3_bridge.hpp"
#include "reward_scorer.hpp"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

class BenchmarkFixture : public benchmark::Fixture {
public:
    void SetUp(const ::benchmark::State& state) {
        fs::create_directories("bench_data/law");
        std::ofstream law_file("bench_data/law/examples.jsonl");
        // Create 100 examples for benchmarking
        for (int i = 0; i < state.range(0); ++i) {
            law_file << "{\"prompt\": \"Test law prompt\", \"ideal_response\": \"Issue: Whether ... Rule: Under Roe v. Wade, 1973 ... Application: Here ... Conclusion: Therefore ...\", \"domain\": \"law\"}\n";
        }
        law_file.close();
    }

    void TearDown(const ::benchmark::State& /*state*/) {
        fs::remove_all("bench_data");
    }
};

BENCHMARK_DEFINE_F(BenchmarkFixture, BM_SchemaInference)(benchmark::State& state) {
    SchemaInferrer inferrer;
    for (auto _ : state) {
        inferrer.infer_from_corpus("bench_data/law");
    }
}
BENCHMARK_REGISTER_F(BenchmarkFixture, BM_SchemaInference)->Arg(10)->Arg(100)->Arg(1000);

static void BM_Z3ConsistencyCheck(benchmark::State& state) {
    Z3Bridge bridge;
    std::vector<LogicalClaim> claims = {{"A", "true"}, {"B", "false"}};
    for (auto _ : state) {
        bridge.check_logical_consistency(claims);
    }
}
BENCHMARK(BM_Z3ConsistencyCheck)->Unit(benchmark::kMicrosecond);

static void BM_FullRewardScoring(benchmark::State& state) {
    ConstraintSchema schema;
    schema.domain = "law";
    schema.structural_rules.push_back({"Issue", true});
    schema.required_entity_types.push_back({"case_citation", R"([A-Z][a-z]+ v\. [A-Z][a-z]+, \d{4})"});

    UnitTestGenerator generator(schema);
    std::vector<GeneratedTest> tests = generator.generate_tests("Prompt", "Ideal");

    RewardScorer scorer("");
    std::string candidate = "Issue: Did the officer ... Rule: Under Roe v. Wade, 1973 ... Application: Here ... Conclusion: Therefore ...";

    for (auto _ : state) {
        scorer.score("Prompt", candidate, schema, tests);
    }
}
BENCHMARK(BM_FullRewardScoring)->Unit(benchmark::kMicrosecond);

BENCHMARK_MAIN();

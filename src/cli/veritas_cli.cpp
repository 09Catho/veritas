#include <iostream>
#include <string>
#include <fstream>
#include "schema_inferrer.hpp"
#include "test_generator.hpp"
#include "reward_scorer.hpp"
#include <nlohmann/json.hpp>

using json = nlohmann::json;

void print_usage() {
    std::cout << "Usage:\n"
              << "  veritas infer-schema --corpus <dir> --output <file>\n"
              << "  veritas gen-tests --schema <file> --output <file>\n"
              << "  veritas score --tests <file> --response <file>\n"
              << "  veritas benchmark --corpus <dir> --domain all\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string command = argv[1];

    if (command == "infer-schema") {
        if (argc < 6) { print_usage(); return 1; }
        std::string corpus_dir = argv[3];
        std::string output_file = argv[5];

        SchemaInferrer inferrer;
        ConstraintSchema schema = inferrer.infer_from_corpus(corpus_dir);

        json j;
        j["domain"] = schema.domain;
        j["expected_response_length_mean"] = schema.expected_response_length_mean;
        j["expected_response_length_stddev"] = schema.expected_response_length_stddev;
        j["min_citation_density"] = schema.min_citation_density;

        std::ofstream out(output_file);
        out << j.dump(4);
        out.close();
        std::cout << "Schema saved to " << output_file << "\n";
    }
    else if (command == "gen-tests") {
        if (argc < 6) { print_usage(); return 1; }
        std::string schema_file = argv[3];
        std::string output_file = argv[5];

        // Mock parsing schema, in a full application would parse the JSON generated
        ConstraintSchema schema;
        schema.domain = "law";

        UnitTestGenerator generator(schema);
        std::vector<GeneratedTest> tests = generator.generate_tests("Prompt", "Ideal");

        json j_tests = json::array();
        for (const auto& t : tests) {
            json t_json;
            t_json["test_name"] = t.test_name;
            t_json["test_type"] = t.test_type;
            j_tests.push_back(t_json);
        }

        std::ofstream out(output_file);
        out << j_tests.dump(4);
        out.close();
        std::cout << "Tests saved to " << output_file << "\n";
    }
    else if (command == "score") {
        if (argc < 6) { print_usage(); return 1; }
        std::string tests_file = argv[3];
        std::string response_file = argv[5];

        std::ifstream f(response_file);
        std::string response((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

        ConstraintSchema schema;
        schema.domain = "law";
        UnitTestGenerator generator(schema);
        std::vector<GeneratedTest> tests = generator.generate_tests("Prompt", "Ideal");

        RewardScorer scorer("");
        RewardResult res = scorer.score("Prompt", response, schema, tests);

        std::cout << "Score: " << res.total_reward << "\n";
    }
    else if (command == "benchmark") {
        if (argc < 6) { print_usage(); return 1; }
        std::cout << "Running benchmark (use the specific binary veritas_benchmark for detailed results)...\n";
    }
    else {
        print_usage();
        return 1;
    }

    return 0;
}

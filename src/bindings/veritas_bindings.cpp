#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "schema_inferrer.hpp"
#include "test_generator.hpp"
#include "reward_scorer.hpp"

namespace py = pybind11;

struct TestSuite {
    ConstraintSchema schema;
    std::vector<GeneratedTest> tests;
};

PYBIND11_MODULE(veritas, m) {
    m.doc() = "VERITAS RLVR verifier Python bindings";

    py::class_<ConstraintSchema>(m, "ConstraintSchema")
        .def(py::init<>())
        .def_readwrite("domain", &ConstraintSchema::domain)
        .def_readwrite("min_citation_density", &ConstraintSchema::min_citation_density)
        .def_readwrite("expected_response_length_mean", &ConstraintSchema::expected_response_length_mean)
        .def_readwrite("expected_response_length_stddev", &ConstraintSchema::expected_response_length_stddev);

    py::class_<GeneratedTest>(m, "GeneratedTest")
        .def(py::init<>())
        .def_readwrite("test_name", &GeneratedTest::test_name)
        .def_readwrite("test_type", &GeneratedTest::test_type)
        .def_readwrite("target_pattern", &GeneratedTest::target_pattern)
        .def_readwrite("expected_score_weight", &GeneratedTest::expected_score_weight);

    py::class_<TestSuite>(m, "TestSuite")
        .def(py::init<>())
        .def_readwrite("schema", &TestSuite::schema)
        .def_readwrite("tests", &TestSuite::tests);

    m.def("load_schema", [](const std::string& corpus_dir) {
        SchemaInferrer inferrer;
        return inferrer.infer_from_corpus(corpus_dir);
    }, py::arg("corpus_dir"), "Infer a schema from a corpus directory");

    m.def("generate_tests", [](const std::string& prompt, const std::string& ideal, const ConstraintSchema& schema) {
        UnitTestGenerator generator(schema);
        TestSuite suite;
        suite.schema = schema;
        suite.tests = generator.generate_tests(prompt, ideal);
        return suite;
    }, py::arg("prompt"), py::arg("ideal"), py::arg("schema"), "Generate unit tests from an ideal response");

    m.def("score", [](const std::string& prompt, const std::string& response, const TestSuite& suite) {
        RewardScorer scorer("");
        RewardResult res = scorer.score(prompt, response, suite.schema, suite.tests);

        py::dict result_dict;
        result_dict["total_reward"] = res.total_reward;
        result_dict["structural_score"] = res.structural_score;
        result_dict["consistency_score"] = res.consistency_score;
        result_dict["test_score"] = res.test_score;
        result_dict["entity_score"] = res.entity_score;
        result_dict["format_score"] = res.format_score;
        result_dict["failure_reasons"] = res.failure_reasons;

        return result_dict;
    }, py::arg("prompt"), py::arg("response"), py::arg("suite"), "Score a candidate response");
}

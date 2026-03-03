import sys
import os
sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), '../build')))

import veritas

def main():
    print("Loading schema from data/law/ ...")
    schema = veritas.load_schema("../data/law/")
    print(f"Schema domain: {schema.domain}")

    prompt = "A police officer stops a vehicle without a warrant and finds narcotics. Is this evidence admissible?"
    ideal = "Issue: Whether warrantless vehicle search violates Fourth Amendment. Rule: Under Carroll v. United States, 1925, vehicles may be searched without a warrant if probable cause exists. Application: The officer must have had articulable probable cause beyond mere suspicion. Conclusion: Evidence admissible only if probable cause threshold met."

    print("Generating tests from prompt and ideal response...")
    suite = veritas.generate_tests(prompt, ideal, schema)
    for test in suite.tests:
        print(f"Generated test: {test.test_name} ({test.test_type})")

    candidate_response = "Issue: Admissibility. Rule: Under Terry v. Ohio, 1968, stop and frisk is allowed. Application: Officer had reasonable suspicion. Conclusion: Admissible."

    print("Scoring candidate response...")
    res = veritas.score(prompt, candidate_response, suite)
    print(f"Total Reward: {res['total_reward']:.4f}")
    print(f"Structural Score: {res['structural_score']:.4f}")
    print(f"Entity Score: {res['entity_score']:.4f}")
    print(f"Consistency Score: {res['consistency_score']:.4f}")
    print(f"Test Score: {res['test_score']:.4f}")
    print(f"Format Score: {res['format_score']:.4f}")

    if res['failure_reasons']:
        print("Failures:")
        for f in res['failure_reasons']:
            print(f" - {f}")

if __name__ == "__main__":
    main()

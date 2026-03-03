import sys
import os
sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), '../build')))

import veritas

class VeritasGRPOVerifier:
    def __init__(self, corpus_dir, prompt, ideal_response):
        self.schema = veritas.load_schema(corpus_dir)
        self.suite = veritas.generate_tests(prompt, ideal_response, self.schema)

    def __call__(self, prompts, completions, **kwargs):
        rewards = []
        for prompt, response in zip(prompts, completions):
            score_dict = veritas.score(prompt, response, self.suite)
            rewards.append(score_dict['total_reward'])
        return rewards

def demo():
    print("Initializing VERITAS TRL GRPOTrainer hook...")
    verifier = VeritasGRPOVerifier(
        "../data/law/",
        "Is evidence admissible?",
        "Issue: ... Rule: ... Application: ... Conclusion: ..."
    )

    prompts = ["Is evidence admissible?"] * 2
    completions = [
        "Issue: Yes. Rule: Yes. Application: Yes. Conclusion: Yes.",
        "Just a plain answer without structure or citations."
    ]

    print("Evaluating rollout batch...")
    rewards = verifier(prompts, completions)
    for i, r in enumerate(rewards):
        print(f"Completion {i} reward: {r:.4f}")

if __name__ == "__main__":
    demo()

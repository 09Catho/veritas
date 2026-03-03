# VERITAS: Verifiable Reward Signal Synthesis

VERITAS is a production-grade C++ framework that automatically synthesizes verifiable reward signals for Reinforcement Learning with Verifiable Rewards (RLVR) in non-mathematical domains like law, biology, chemistry, and clinical reasoning.

## Research Motivation

DeepSeek R1 (arXiv:2501.12948) and OpenAI o1 demonstrated that RLVR — training LLMs using pure reinforcement learning against deterministic reward functions — produces emergent chain-of-thought reasoning without any supervised fine-tuning. This works brilliantly for math and code, but completely breaks down for domains like law, biology, chemistry, and medicine because nobody has built automatic verifiers for those domains. Researchers are hand-crafting reward functions one domain at a time. VERITAS solves this by automatically inferring formal constraint schemas from ideal responses and executing formal constraint solvers (e.g. Z3) and auto-generated unit tests.

## Architecture

```
+-------------------------------------------------+
| VERITAS Framework                               |
|                                                 |
|  +-------------------+   +-------------------+  |
|  | Schema Inference  |   | Formal Constraint |  |
|  | Engine            |   | Solver Bridge     |  |
|  +-------------------+   +-------------------+  |
|          |                         |            |
|          v                         v            |
|  +-------------------+   +-------------------+  |
|  | Unit Test Gen     |-->| Composite Reward  |  |
|  +-------------------+   | Scorer            |  |
|                          +-------------------+  |
|                                   |             |
|                                   v             |
|  +--------------------------------------------+ |
|  | Python Binding Layer                       | |
|  +--------------------------------------------+ |
+-------------------------------------------------+
```

## Usage Example

### 1. Infer Schema

```bash
veritas infer-schema --corpus ./data/law/ --output schema.json
```

### 2. Generate Tests

```bash
veritas gen-tests --schema schema.json --output tests.json
```

### 3. Score Response

```bash
veritas score --tests tests.json --response response.txt
```

### 4. Integration with TRL GRPOTrainer

```python
import veritas

schema = veritas.load_schema("./data/law/")
tests = veritas.generate_tests(prompt, ideal_response, schema)

def veritas_reward_function(prompts, completions, **kwargs):
    rewards = []
    for prompt, response in zip(prompts, completions):
        score_dict = veritas.score(prompt, response, tests)
        rewards.append(score_dict['total_reward'])
    return rewards

# Pass to GRPOTrainer
```

## Benchmark Results

| Domain | schema_infer_ms | test_gen_ms | score_latency_μs | throughput_rps |
|---|---|---|---|---|
| Law | TBD | TBD | TBD | TBD |
| Biology | TBD | TBD | TBD | TBD |
| Chemistry | TBD | TBD | TBD | TBD |
| Clinical | TBD | TBD | TBD | TBD |

## Research Gaps Addressed

Unlike existing work (Autoverify, RLTF, CodeRL) which focuses purely on code synthesis or formal mathematical proofs, VERITAS provides an end-to-end framework for extracting structured rule sets from natural language domain data, and verifying multi-hop reasoning over non-mathematical constraints.

# Autoresearch Prism Ternary Kernel Task

This repository is the replay spec for the ternary kernel competition.

The coordinator stores only this repo URL, a pinned `base_ref`, replay commands, result path, patch limits, and allowed patch paths. The validator stays generic: it clones this repo, checks out the pinned base ref, applies a miner patch, runs the repo-owned commands, and reads the repo-owned result JSON.

## Miner Surface

Only these paths are miner-owned:

- `src/kernel.cpp`
- `include/kernel.h`

All other files define the scorer harness and result contract.

## Replay Commands

```bash
./scripts/setup.sh
./scripts/benchmark.sh
```

The benchmark writes:

```text
results/last_run.json
```

## Result Contract

The JSON result includes:

- `heldout_ppl`: minimized quality metric compatible with the coordinator's primary metric field
- `speedup`: maximized secondary metric
- `valid`: boolean correctness gate
- `max_abs_error`, `mean_abs_error`
- `scorer_revision`, `scorer_backend`, `kernel_format`, `result_contract_version`

Public traces are deterministic smoke traces. Validators may provide private traces through `KERNEL_TRACE_PATH` without changing miner-owned code.


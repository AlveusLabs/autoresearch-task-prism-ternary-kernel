# Ternary Kernel Replay Spec

## Scorer Revision

`kernel-cpp-ternary-v1`

This first production-shaped kernel scorer is intentionally repo-owned and dependency-light. It validates the kernel replay contract, patch surface, result path, and generic validator flow before introducing heavier compiled-model scorers.

Prism/llama.cpp integration can be introduced as a future scorer revision by changing this repository's harness and pinning a new immutable base ref.

## Hidden Compatibility

The public benchmark reads `fixtures/public_trace.json` by default. Validators can set `KERNEL_TRACE_PATH` to a private trace file with the same schema:

```json
{
  "trace_id": "validator-hidden-ternary-v1",
  "quant_mode": "ternary",
  "rows": 32,
  "cols": 256,
  "outputs": 128,
  "seed": 20260514,
  "repeats": 20
}
```

## Allowed Patch Paths

- `src/kernel.cpp`
- `include/kernel.h`

## Commands

```bash
./scripts/setup.sh
./scripts/benchmark.sh
```

## Result Path

`results/last_run.json`


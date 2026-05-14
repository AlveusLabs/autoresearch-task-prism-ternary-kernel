#!/usr/bin/env python3

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys


REPO_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_TRACE = REPO_ROOT / "fixtures" / "public_trace.json"
DEFAULT_BINARY = REPO_ROOT / "build" / "kernel_bench"
DEFAULT_RESULT = REPO_ROOT / "results" / "last_run.json"


def _load_trace(path: Path) -> dict[str, object]:
    payload = json.loads(path.read_text(encoding="utf-8"))
    required = {"trace_id", "quant_mode", "rows", "cols", "outputs", "seed", "repeats"}
    missing = sorted(required - set(payload))
    if missing:
        raise ValueError(f"trace missing fields: {', '.join(missing)}")
    return payload


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", default=str(DEFAULT_BINARY))
    parser.add_argument("--trace", default=os.getenv("KERNEL_TRACE_PATH", str(DEFAULT_TRACE)))
    parser.add_argument("--result", default=os.getenv("AUTORESEARCH_RESULT_PATH", str(DEFAULT_RESULT)))
    args = parser.parse_args()

    binary = Path(args.binary)
    trace_path = Path(args.trace)
    result_path = Path(args.result)
    if not binary.exists():
        raise SystemExit(f"benchmark binary not found: {binary}")

    trace = _load_trace(trace_path)
    command = [
        str(binary),
        "--rows",
        str(int(trace["rows"])),
        "--cols",
        str(int(trace["cols"])),
        "--outputs",
        str(int(trace["outputs"])),
        "--repeats",
        str(int(trace["repeats"])),
        "--seed",
        str(int(trace["seed"])),
        "--mode",
        str(trace["quant_mode"]),
    ]
    proc = subprocess.run(command, cwd=str(REPO_ROOT), text=True, capture_output=True, check=False)
    if proc.stderr:
        sys.stderr.write(proc.stderr)
    try:
        result = json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        raise SystemExit(f"benchmark did not emit JSON: {exc}\nstdout={proc.stdout!r}") from exc

    result.update(
        {
            "trace_id": str(trace["trace_id"]),
            "quant_mode": str(trace["quant_mode"]),
            "scorer_revision": os.getenv("AUTORESEARCH_SCORER_REVISION", "kernel-cpp-ternary-v1"),
            "scorer_backend": "repo-owned-cpp-kernel",
            "kernel_format": os.getenv("AUTORESEARCH_KERNEL_FORMAT", "ternary-matmul-v1"),
            "result_contract_version": 1,
        }
    )
    result_path.parent.mkdir(parents=True, exist_ok=True)
    result_path.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps(result, sort_keys=True))
    return int(proc.returncode)


if __name__ == "__main__":
    raise SystemExit(main())


from __future__ import annotations

import json
from pathlib import Path
import subprocess


ROOT = Path(__file__).resolve().parents[1]


def test_public_smoke_result_contract() -> None:
    subprocess.run(["bash", "scripts/setup.sh"], cwd=ROOT, check=True)
    subprocess.run(["bash", "scripts/benchmark.sh"], cwd=ROOT, check=True)
    result = json.loads((ROOT / "results" / "last_run.json").read_text(encoding="utf-8"))

    assert result["result_contract_version"] == 1
    assert result["scorer_revision"] == "kernel-cpp-ternary-v1"
    assert result["kernel_format"] == "ternary-matmul-v1"
    assert result["valid"] is True
    assert result["heldout_ppl"] >= 1.0
    assert result["speedup"] > 0.0


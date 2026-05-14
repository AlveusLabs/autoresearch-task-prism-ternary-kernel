#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mkdir -p "$ROOT/build"

"${CXX:-g++}" \
  -std=c++17 \
  -O3 \
  -Wall \
  -Wextra \
  -I"$ROOT/include" \
  "$ROOT/harness/benchmark_main.cpp" \
  "$ROOT/src/kernel.cpp" \
  -o "$ROOT/build/kernel_bench"


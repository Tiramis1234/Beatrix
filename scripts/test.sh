#!/usr/bin/env bash
# Builds and runs the unit + regression tests with coverage, then enforces the coverage gate.
# Used by the pre-push hook; see AGENTS.md (Stack and Commands).
set -euo pipefail

root=$(git rev-parse --show-toplevel)
cd "$root"

preset=linux-coverage
build_dir="build/$preset"

cmake --preset "$preset"
find "$build_dir" -name '*.gcda' -delete
cmake --build --preset "$preset"
ctest --preset "$preset"

# src/app is a thin GUI layer without logic and is excluded from the gate (ADR-0010).
gcovr --root . "$build_dir" \
    --filter 'src/model/' \
    --filter 'src/engine/' \
    --exclude-throw-branches \
    --exclude-unreachable-branches \
    --fail-under-line 90 \
    --fail-under-branch 90 \
    --print-summary

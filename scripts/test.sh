#!/usr/bin/env bash
# Builds and runs the unit, regression and GUI tests with coverage, then enforces the coverage gate.
# Used by the pre-push hook; see AGENTS.md (Stack and Commands).
set -euo pipefail

root=$(git rev-parse --show-toplevel)
cd "$root"

# Git Bash on Windows: MSVC has no gcovr coverage, so build and run all tests only.
# The coverage gate runs on Linux and in the linux CI job.
case "$(uname -s)" in
    MINGW* | MSYS* | CYGWIN*)
        cmake --preset windows-msvc
        cmake --build --preset windows-msvc
        ctest --preset windows-msvc
        exit 0
        ;;
esac

preset=linux-coverage
build_dir="build/$preset"

if ! command -v xvfb-run >/dev/null; then
    echo "xvfb-run not found; GUI tests need it (Fedora: sudo dnf install xorg-x11-server-Xvfb)" >&2
    exit 1
fi

cmake --preset "$preset"
find "$build_dir" -name '*.gcda' -delete
cmake --build --preset "$preset"
# GUI tests start the JUCE desktop; a virtual X server keeps them headless and off the user's screen.
xvfb-run -a ctest --preset "$preset"

# src/app is a thin GUI layer without logic and is excluded from the gate (ADR-0010).
gcovr --root . "$build_dir" \
    --filter 'src/model/' \
    --filter 'src/engine/' \
    --exclude-throw-branches \
    --exclude-unreachable-branches \
    --fail-under-line 90 \
    --fail-under-branch 90 \
    --print-summary

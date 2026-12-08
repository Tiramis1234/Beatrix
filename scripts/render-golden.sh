#!/usr/bin/env bash
# Regenerates the golden WAV files in tests/e2e/golden/ from the projects in tests/e2e/projects/.
# The golden render test only reads them, so run this after a change that is meant to alter the sound
# (the synth, the mixer, the exporter, the kit) and commit the new files with an explanation.
# Usage: scripts/render-golden.sh
set -euo pipefail

root=$(git rev-parse --show-toplevel)
cd "$root"

case "$(uname -s)" in
    MINGW* | MSYS* | CYGWIN*)
        preset=windows-msvc
        tool="build/$preset/tests/Debug/beatrix_render_golden.exe"
        ;;
    *)
        preset=linux-debug
        tool="build/$preset/tests/beatrix_render_golden"
        ;;
esac

cmake --preset "$preset"
cmake --build --preset "$preset" --target beatrix_render_golden

"$tool" tests/e2e/projects/golden.btx tests/e2e/golden/golden.wav

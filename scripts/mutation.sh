#!/usr/bin/env bash
# Runs Mull mutation testing on beatrix_tests (src/model, src/engine) with the 80% threshold.
# Ubuntu 24.04 and WSL: installs the pinned Mull if missing, builds linux-mutation and runs Mull.
# Git Bash on Windows: runs this script inside the WSL distribution Ubuntu-24.04 (ADR-0044).
# Unlike CI, it mutates all of the code, not only the lines changed against main.
set -euo pipefail

# No git here: on /mnt/c a Windows checkout is owned by another user and git refuses it in WSL.
cd "$(dirname "$0")/.."

distro=Ubuntu-24.04

case "$(uname -s)" in
    MINGW* | MSYS*)
        # wsl.exe -l prints UTF-16, so drop the NUL bytes and carriage returns before matching.
        if ! command -v wsl.exe >/dev/null ||
            ! wsl.exe -l -q 2>/dev/null | tr -d '\0\r' | grep -qx "$distro"; then
            echo "WSL distribution $distro not found; install it from PowerShell: wsl --install -d $distro" >&2
            exit 1
        fi
        # --cd takes a Windows path; MSYS_NO_PATHCONV stops Git Bash from rewriting the arguments.
        windows_dir=$(pwd -W)
        MSYS_NO_PATHCONV=1 exec wsl.exe -d "$distro" --cd "$windows_dir" -- bash scripts/mutation.sh
        ;;
esac

# Keep in sync with the mutation job in .github/workflows/ci.yml (ADR-0016).
mull_version=0.36.0
mull_llvm=18.1.3
mull_base_url="https://github.com/mull-project/mull/releases/download/$mull_version"
mull_packages=(
    "Mull-$mull_version-ubuntu-amd64-24.04.deb"
    "Mull-18-$mull_version-LLVM-$mull_llvm-ubuntu-amd64-24.04.deb"
)
# Keep in sync with LINUX_DEPS in .github/workflows/ci.yml; the CI runner already has the toolchain.
build_deps=(
    clang g++ cmake git curl ca-certificates
    ninja-build xvfb gcovr
    libasound2-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libxcomposite-dev
)
mull_plugin=/usr/lib/mull-ir-frontend-18

tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT

as_root() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    else
        sudo "$@"
    fi
}

install_mull() {
    if ! command -v apt-get >/dev/null; then
        echo "Mull for LLVM 18 not found and apt-get is missing; run this script in WSL $distro" >&2
        echo "or in a container: podman run --rm -it -v \"\$PWD\":/src ubuntu:24.04" >&2
        exit 1
    fi
    as_root env DEBIAN_FRONTEND=noninteractive apt-get update
    as_root env DEBIAN_FRONTEND=noninteractive apt-get install -y "${build_deps[@]}"

    local package
    for package in "${mull_packages[@]}"; do
        curl -fsSL -o "$tmp_dir/$package" "$mull_base_url/$package"
    done
    as_root env DEBIAN_FRONTEND=noninteractive apt-get install -y \
        "$tmp_dir/${mull_packages[0]}" "$tmp_dir/${mull_packages[1]}"
}

if ! command -v mull-runner-18 >/dev/null || [ ! -e "$mull_plugin" ]; then
    install_mull
fi

cmake --preset linux-mutation
cmake --build --preset linux-mutation --target beatrix_tests

log="$tmp_dir/mull.log"
mull-runner-18 --mutation-score-threshold 80 build/linux-mutation/tests/beatrix_tests 2>&1 | tee "$log"

# Mull passes when it finds nothing to mutate, which here means the build was not instrumented.
if grep -q 'No mutants found' "$log"; then
    echo "Mull found no mutants; delete build/linux-mutation and run the script again" >&2
    exit 1
fi

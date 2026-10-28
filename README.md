# Beatrix

A step-sequencer DAW in the spirit of FL Studio, built in C++ with JUCE 8. See [docs/architecture.md](docs/architecture.md) for the planned MVP scope and architecture.

## Setup

Once per machine/clone — full details in [AGENTS.md](AGENTS.md#local-setup):

```bash
winget install --id GitHub.cli        # or: brew install gh
gh auth login
gh auth refresh -s project
git config core.hooksPath .githooks
```

## Build and Test

Install the toolchain first (see [Stack and Commands](AGENTS.md#stack-and-commands)). JUCE and Catch2 are downloaded by CMake on the first configure.

```bash
cmake --preset linux-debug             # Windows: windows-msvc
cmake --build --preset linux-debug
ctest --preset linux-debug
build/linux-debug/src/app/app_artefacts/Debug/Beatrix   # run the app
scripts/test.sh                        # tests + coverage gate (Windows: tests only; also run by the pre-push hook)
```

## Contributing

- Working standards, roles, branching, commits, and TDD rules: [AGENTS.md](AGENTS.md)
- Architecture: [docs/architecture.md](docs/architecture.md)
- Architecture decisions: [docs/adr/](docs/adr/README.md)
- Contributors and roles: [docs/CONTRIBUTORS.md](docs/CONTRIBUTORS.md)

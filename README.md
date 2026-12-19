<div align="center">

<img src="docs/ui/logo-banner.png" alt="Beatrix" width="560">

**A step-sequencer DAW in the spirit of FL Studio, built in C++ with JUCE 8.**

[![CI](https://github.com/Tiramis1234/Beatrix/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Tiramis1234/Beatrix/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-e8457c?logo=cplusplus&logoColor=white)
![JUCE 8](https://img.shields.io/badge/JUCE-8-e8457c)
![CMake](https://img.shields.io/badge/CMake-%E2%89%A5%203.25-e8457c?logo=cmake&logoColor=white)

[Status](docs/status.md) · [Architecture](docs/architecture.md) · [Docs](docs/README.md) · [ADRs](docs/adr/README.md)

</div>

> [!NOTE]
> Beatrix is an MVP in progress and does not produce sound through an audio device yet. See [what is implemented so far](docs/status.md).

## Design preview

![Mockup of the Beatrix main window: transport bar, channel rack and mixer](docs/ui/main-window.png)

<p align="center"><em>Target design mockup, not a screenshot of the current app. See the <a href="docs/ui/README.md">UI mockup notes</a>.</em></p>

## Features

Condensed from [docs/status.md](docs/status.md), which is the source of truth.

| Area   | Done | Planned |
| ------ | ---- | ------- |
| Model  | Tempo and patterns of 16, 24, 32 or 64 steps with up to 8 channels, change notifications, channel names and instruments, mixer track state, saving and opening `.btx` projects (Ctrl+S, Ctrl+Shift+S, Ctrl+O, also in the File menu) | |
| Engine | Sample-accurate step clock, instrument interface and render, lock-free project snapshots, channel and master volume, pan, mute and solo, sampler, synth with envelope and filter, WAV export | |
| GUI    | Main window layout, look and feel with embedded fonts, play, stop and tempo controls, instrument editors with preview, dropping a sample file on a channel, the Export WAV dialog | Step grid, mixer strips and meters, audio settings, playback through the device |

## Architecture

```mermaid
flowchart LR
    app --> engine --> model
```

- **`app`**: the JUCE GUI (`beatrix_gui` library) and the executable.
- **`engine`**: step clock, instrument interface and rendering; runs without an audio device.
- **`model`**: project state such as tempo, patterns, channels and mixer tracks.

More in [docs/architecture.md](docs/architecture.md), which also describes the full MVP target, and in the [module docs](docs/README.md#modules).

## Quick start

Install the toolchain first (see [Stack and Commands](AGENTS.md#stack-and-commands)). CMake downloads JUCE and Catch2 on the first configure. Step-by-step instructions are in [Getting started](docs/guides/getting-started.md) and [Testing](docs/guides/testing.md).

<details open>
<summary><strong>Linux</strong></summary>

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug                              # headless: xvfb-run -a ctest --preset linux-debug
build/linux-debug/src/app/app_artefacts/Debug/Beatrix   # run the app
scripts/test.sh                                         # tests + coverage gate, also run by the pre-push hook
```

</details>

<details>
<summary><strong>Windows</strong></summary>

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc
ctest --preset windows-msvc
build\windows-msvc\src\app\app_artefacts\Debug\Beatrix.exe   # run the app
scripts/test.sh                                              # Git Bash; tests only, also run by the pre-push hook
```

</details>

The app starts with a drum kit: the build copies the CC0 samples from `assets/samples/` to `samples/` next to the binary, where the app looks for them. `python scripts/generate-drum-kit.py` regenerates them ([ADR-0031](docs/adr/0031-default-project-and-sample-loading.md)).

## Contributing

Set up once per machine or clone ([details](AGENTS.md#local-setup)):

```bash
winget install --id GitHub.cli        # or: brew install gh
gh auth login
gh auth refresh -s project
git config core.hooksPath .githooks
```

| Read this                                       | For                                               |
| ----------------------------------------------- | ------------------------------------------------- |
| [AGENTS.md](AGENTS.md)                          | Working standards, roles, branching, commits, TDD |
| [docs/README.md](docs/README.md)                | Documentation index: modules, guides, status      |
| [docs/adr/](docs/adr/README.md)                 | Architecture decisions                            |
| [docs/CONTRIBUTORS.md](docs/CONTRIBUTORS.md)    | Contributors and roles                            |

---

<sub>Internal team project: private repository, no license.</sub>

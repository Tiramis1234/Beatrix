# ADR-0022: Mutation testing for the GUI

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #89

## Context

Mull mutated only `src/model` and `src/engine` (ADR-0012), so GUI code could change without the 80% threshold applying to it. The GUI issues still to come (#29, #35, #36, #43, #44, #60, #61) will add most of their logic to `src/app`.

GUI code is tested by `beatrix_gui_tests`, a separate executable from `beatrix_tests`. It links `model` and `engine`, and both are instrumented in the mutation build. `src/app` already calls into `model`, so a single filter reports model mutants in the GUI run too (165 mutants instead of 116). Those tests do not aim to cover `model` or `engine`, so survivors there would lower the GUI score and could fail a pull request for the wrong reason.

## Decision

We will instrument the `gui` library and run Mull once per test executable, each with its own config:

- `mull.yml` lists `src/model`, `src/engine` and `src/app`. The Mull compiler plugin reads it during the build, so all three get mutants. It is also the default for the `beatrix_tests` run.
- `mull-gui.yml` lists only `src/app`. The `beatrix_gui_tests` run selects it with `MULL_CONFIG`, so that run reports only GUI mutants.

Each run has its own 80% threshold. The `mutation` job adds `gitDiffRef` and `gitProjectRoot` to both configs, as described in ADR-0012 and ADR-0018.

The `app` executable is not instrumented, so `src/app/Main.cpp` stays outside mutation testing. It only starts the application, and no test links it, so its mutants could never be killed.

## Alternatives Considered

- **Generate the GUI config in CI** — keeps one file in the repository, but the filter would no longer be available to a local run, and local and CI runs could drift apart.
- **No filter, one config for both runs** — the simplest setup, but `model` and `engine` mutants that the GUI tests were never meant to kill would count against the GUI score.
- **Two mutation builds, one per executable** — no runtime filter is needed, but everything is compiled twice and the job takes longer, without changing the score.

## Consequences

- The GUI issues listed above get the 80% threshold on the GUI lines they change. New files count in full (ADR-0018), so a pull request that adds a GUI class needs tests that kill its mutants.
- "No mutants found", defined in ADR-0018 for `src/model` and `src/engine`, now applies to each run separately: the pull request changes no mutable lines in the code that run scores. A pull request that changes only GUI code reports it for `beatrix_tests`, and one that changes only `model` or `engine` reports it for `beatrix_gui_tests`. Both cases pass.
- The `mutation` job gets a second run and needs `xvfb-run`, like the other GUI test runs.
- The two configs must keep the same mutators and timeout. A new mutable directory goes in `mull.yml`, and in `mull-gui.yml` only if it belongs to the GUI.
- Mutants of `src/app` are compiled into `beatrix_gui_tests` from the config in force during the build. Ninja does not track `MULL_CONFIG`, so changing the config requires recompiling the sources.
- A full run on `src/app` scores 55% (64 of 116) when this decision is made, below the 80% threshold. The job scores only changed lines, so it does not report this. Most survivors are in `TransportBar.cpp` from #31.
- Three mutants in `BeatrixLookAndFeel.cpp` survive because no test can reach them without changing production code: `int size = 0` is overwritten by `getNamedResource`, `size <= 0` differs from `size < 0` only for an empty resource and no font file is empty, and `setDefaultSansSerifTypefaceName` has no effect because `getTypefaceForFont` handles the default name first.

# Architecture Decision Records

This folder records significant decisions about the project. See [AGENTS.md](../../AGENTS.md#architecture-decision-records-adr) for when to write one.

To add an ADR, copy [template.md](template.md) to `NNNN-short-title.md` (next free number) and add it to the index below.

## Index

| ADR                                                     | Title                                | Status   |
| ------------------------------------------------------- | ------------------------------------ | -------- |
| [0001](0001-record-architecture-decisions.md)           | Record architecture decisions        | Accepted |
| [0002](0002-trunk-based-branching-on-main.md)           | Trunk-based branching on `main`      | Accepted |
| [0003](0003-issue-driven-agent-workflow.md)             | Issue-driven agent workflow          | Accepted |
| [0004](0004-test-driven-development.md)                 | Test-driven development              | Accepted |
| [0005](0005-roles-and-pre-push-checks.md)               | Roles, owner-only issues, pre-push   | Accepted |
| [0006](0006-server-side-enforcement.md)                 | Enforce workflow rules on GitHub     | Accepted |
| [0007](0007-local-script-opens-prs.md)                  | Local script opens PRs               | Accepted |
| [0008](0008-prioritized-backlog-and-self-assignment.md) | Prioritized backlog, self-assignment | Accepted |
| [0009](0009-internal-unlicensed-private-project.md)     | Internal, unlicensed, private        | Accepted |
| [0010](0010-cmake-juce-catch2-build-stack.md)           | CMake, JUCE and Catch2 build stack   | Accepted |
| [0011](0011-gui-library-and-gui-tests.md)               | GUI library and GUI test runner      | Accepted |
| [0012](0012-ci-workflow.md)                             | CI build, test and mutation workflow | Accepted |
| [0013](0013-embedded-fonts-and-look-and-feel.md)        | Embedded fonts and look and feel     | Accepted |
| [0014](0014-tool-agnostic-agent-roles.md)               | Tool-agnostic agent roles            | Accepted |
| [0015](0015-value-type-model-and-project-document.md)   | Value type model, ProjectDocument    | Accepted |
| [0016](0016-install-mull-from-github-releases.md)       | Install Mull from GitHub Releases    | Accepted |
| [0017](0017-sample-accurate-step-clock.md)              | Sample-accurate step clock           | Accepted |
| [0018](0018-mutate-files-added-by-a-pull-request.md)    | Mutate files added by a pull request | Accepted |
| [0019](0019-transport-interface-for-the-gui.md)         | Transport interface for the GUI      | Accepted |
| [0020](0020-channel-instruments-and-naming.md)          | Channel instruments and naming       | Accepted |
| [0021](0021-mixer-track-state.md)                       | Mixer track state in the model       | Accepted |
| [0022](0022-mutation-testing-for-the-gui.md)            | Mutation testing for the GUI         | Accepted |
| [0023](0023-instrument-interface.md)                    | Instrument interface and the engine  | Accepted |
| [0024](0024-realtime-snapshot-handoff.md)               | Realtime snapshot handoff            | Accepted |
| [0025](0025-track-and-master-volume.md)                 | Track and master volume in the engine | Accepted |
| [0026](0026-sampler-instrument.md)                      | One-shot sampler instrument and factory | Accepted |
| [0027](0027-mixer-strips-in-the-gui.md)                 | Mixer strips in the GUI              | Accepted |
| [0028](0028-audio-host.md)                              | Audio host and engine transport      | Accepted |
| [0029](0029-channel-rack-step-grid.md)                  | Channel rack step grid               | Accepted |
| [0030](0030-sample-loader.md)                           | Loading sample files                 | Accepted |
| [0031](0031-default-project-and-sample-loading.md)      | Default project and sample loading   | Accepted |
| [0032](0032-playhead-highlight-in-the-channel-rack.md)  | Playhead highlight in the channel rack | Accepted |
| [0033](0033-audio-settings-in-user-settings.md)        | Audio settings in user settings      | Accepted |
| [0034](0034-mute-and-solo-in-the-engine.md)             | Mute and solo in the engine          | Accepted |
| [0035](0035-constant-power-pan.md)                      | Constant-power pan                   | Accepted |
| [0036](0036-renaming-channels-in-the-rack.md)           | Renaming channels in the rack        | Accepted |
| [0037](0037-instrument-editor-and-channel-preview.md)   | Instrument editor and channel preview | Accepted |
| [0038](0038-synth-oscillator.md)                        | Synth oscillator                     | Accepted |
| [0039](0039-per-person-work-log.md)                    | Per-person work log                  | Accepted |
| [0040](0040-peak-meters-and-clip-indicator.md)            | Peak meters and the clip indicator   | Accepted |
| [0041](0041-add-and-remove-channels-in-the-rack.md)       | Adding and removing channels in the rack | Accepted |
| [0042](0042-reload-samples-on-sample-rate-change.md)      | Reloading samples when the device sample rate changes | Accepted |
| [0043](0043-offline-wav-export.md)                      | Offline WAV export                   | Accepted |
| [0044](0044-run-mutation-tests-locally-through-wsl.md)  | Run mutation tests locally through WSL | Accepted |
| [0045](0045-btx-project-format.md)                      | The .btx project format and saving   | Accepted |
| [0046](0046-remember-the-window-state.md)               | Remembering the window size and position | Accepted |
| [0047](0047-opening-btx-projects.md)                   | Opening .btx projects                | Accepted |
| [0048](0048-clear-a-channels-steps.md)                  | Clearing a channel's steps from the channel menu | Accepted |
| [0049](0049-unsaved-changes-prompt.md)                 | Unsaved changes prompt               | Accepted |
| [0049](0049-synth-envelope-filter-and-instrument-reset.md) | Synth envelope, filter and instrument reset | Accepted |
| [0050](0050-per-track-effect-chain-slot.md)              | Per-track effect chain slot          | Accepted |
| [0052](0052-realtime-allocation-tests.md)                 | Real-time allocation tests           | Accepted |
| [0053](0053-golden-wav-render-test.md)                    | The golden WAV render test           | Accepted |
| [0054](0054-drop-a-sample-on-a-channel-row.md)            | Drop a sample file on a channel row  | Accepted |
| [0055](0055-embedded-logo-mark.md)                        | The embedded logo mark               | Accepted |
| [0056](0056-sampler-pitch.md)                             | Sampler pitch by resampling on playback | Accepted |
| [0057](0057-scroll-the-channel-rack.md)                   | Scrolling the channel rack           | Accepted |
| [0058](0058-menu-bar-and-command-manager.md)              | Menu bar and one command manager     | Accepted |
| [0059](0059-pattern-length.md)                            | Pattern length of 16, 24, 32 or 64 steps | Accepted |
| [0060](0060-undo-history.md)                              | Undo history as snapshots of the project | Accepted |

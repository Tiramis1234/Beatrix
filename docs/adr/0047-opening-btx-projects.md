# ADR-0047: Opening .btx projects

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #46

## Context

[ADR-0045](0045-btx-project-format.md) fixed the format and how it is written. Opening has to cope with files that are damaged, edited by hand, written by a newer Beatrix or that point at samples which are gone.

## Decision

- `loadProjectJson(json, projectFile, fileExists)` in `model` returns either a whole project or an error, never a partly read one.
- **Strict reading.** A missing key, a wrong type, other than 16 steps, other than 1 to 8 channels, an unknown instrument or waveform, or an empty channel name rejects the file. The error names the value, for example `channels[2].synth.note`.
- **Lenient where the model already is.** Numbers outside their range are clamped by the model's setters. Unknown keys are ignored.
- `formatVersion` is checked first. Any version other than 1 is rejected, and a larger one says the project was saved by a newer Beatrix.
- **Missing samples** are not errors. The channel keeps its path, so saving again loses nothing, and the result carries one warning per channel. The channel is silent because the sample cannot be loaded.
- Relative sample paths are resolved against the directory of the `.btx` file.
- **In the app**, Ctrl+O calls `MainComponent::openProject()`. The dialog, the reader and the error and warning reports are injected, as for saving. A successful open closes the instrument editors, calls `ProjectDocument::replace`, reloads all samples and makes the file the current one. A failed or cancelled open changes nothing.

## Alternatives Considered

- **Fill missing or wrong values with defaults** — opens more files, but a damaged project would silently turn into a different one and the next save would overwrite the original.
- **Clear the path of a missing sample** — the channel would be silent for the same reason, but saving would lose which file it used.

## Consequences

- Adding a key to the format needs `formatVersion` 2 and a migration, because version 1 files must keep loading (`tests/regression/fixtures/format-v1.btx`).
- `juce::JSON` ignores text after the top-level object. The loader requires the text to end with `}`, which catches appended garbage but not a second object.
- A sample path that was relative in memory comes back absolute. The app only creates absolute paths.
- Opening discards unsaved changes without asking until #116.

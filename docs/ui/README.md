# UI Mockup

Target look of the Beatrix MVP GUI described in [architecture.md](../architecture.md). Build the JUCE GUI against these screens. Colors: graphite `#1c1b1a`, panel `#242321`, line `#3a3734`, cream `#ece8e3`, muted `#9a948c`, pink accent `#e8457c`, plus the two playing-column shades: `#f7799f` for an active step and `#4a4642` for an inactive one. Fonts: Space Grotesk (UI) and JetBrains Mono (values, labels), embedded in the app from [`assets/fonts/`](../../assets/fonts) with their OFL licences (ADR-0013).

## Logo

![Logo](logo.png)

Six bars are the rhythm pulse; the tallest, pink one is the accent on step 1. Shown on dark and light backgrounds, as the app icon, in the taskbar and at 16 px.

The app embeds the mark alone from [`assets/images/LogoMark.png`](../../assets/images/LogoMark.png) (256×256, transparent) and uses it in the transport bar, the title bar and the taskbar (ADR-0055).

`logo-banner.png`, used in the root README, is the dark panel cropped from `logo.png`.

## Main Window

![Main window](main-window.png)

One window in three areas, top to bottom: transport bar, channel rack, mixer. The transport bar is a fixed 72 px tall; the channel rack and the mixer share the remaining height at 450:380, so the proportions hold when the window is resized. The window cannot be smaller than 1024×640, which still fits a 1366×768 screen and a 1920×1080 screen at 150% scaling.

### Transport Bar

![Transport bar: stopped and playing](transport.png)

Top row stopped, bottom row playing.

- Logo and the current project file name (`untitled.btx` until saved). The app draws the 30 px mark without the "beatrix" wordmark and line, so the file name keeps its room.
- Stop (returns to step 1) and Play; Play turns pink while playing.
- Step counter `NN / 16` (the total follows the pattern length: 16, 24, 32 or 64).
- Tempo 40–300 BPM in 0.1 BPM steps: `<` / `>` change it by 0.1 BPM, `<<` / `>>` by 1 BPM, with a slider right of them (the mockup still shows −/+ and no slider).
- Master L/R level meter.
- **Audio settings** opens the device dialog (JUCE `AudioDeviceSelectorComponent`, not mocked).
- **Export WAV** starts the offline render.

### Channel Rack

- A **Channel rack** title at the top left and, right-aligned, `Pattern 1 · 1/16 · N / 8 channels` with the channel count.
- Up to 8 channels, one row each: number, name, instrument tag (`SMP` sampler, `SYN` synth).
- 16 step cells per row by default (24, 32 or 64 with the Steps selector under the title; the grid then scrolls sideways when it does not fit); every 4th step number is bold. An active step is pink.
- The playing step column is highlighted while the transport runs: its active step is a brighter pink (`#f7799f`) and its inactive steps a warm grey (`#4a4642`), without the group-of-four alternation.
- Clicking the instrument tag opens the channel's instrument editor.

### Mixer

- A **Mixer** title at the top left, above the strips.
- One strip per channel plus **Master**, in channel order.
- Per strip: pan, mute (**M**, pink when on), solo (**S**, cream when on), stereo peak meter, volume fader with the value in dB.
- The master meter is pink.

## Instrument Editors

### Sampler

![Sampler editor](sampler-editor.png)

- File path with sample rate, channels and length; **Load sample** and **Preview**.
- Waveform of the loaded sample with a time ruler.
- **Gain** (−∞ to +6 dB) and **Pitch** (±24 semitones, whole steps in the editor). The middle `0` label under the pitch slider is not drawn.

### Synth

![Synth editor](synth-editor.png)

- Waveform selector: sine, saw, square, triangle; per-channel **Note** (default C3); **Preview**.
- One-cycle waveform view and the amp envelope shape.
- Envelope: **Attack**, **Decay**, **Sustain**, **Release**.
- Filter and output: **Cutoff** (20 Hz–20 kHz), **Resonance** (0–1), **Gain**.

## Not Mocked

- Audio settings dialog: the stock JUCE device selector.
- WAV export progress and cancel dialog.
- Clip indicator on the master strip.

## Source

Mockup sources live in [`source/`](source/). Open them in a browser; the `.dc.html` files need `support.js` next to them and an internet connection (they load React and fonts from CDNs).

| Screen                                       | Source                                                 |
| -------------------------------------------- | ------------------------------------------------------ |
| Logo, main window, sampler editor, transport | [`beatrix-ui.dc.html`](source/beatrix-ui.dc.html)      |
| Transport bar                                | [`transport.dc.html`](source/transport.dc.html)        |
| Synth editor                                 | [`synth-editor.html`](source/synth-editor.html)        |

PNGs are 1× browser screenshots of these files. After changing a source, re-export its PNG.

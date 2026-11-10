#!/usr/bin/env python3
"""Writes the synthesized drum kit in assets/samples (CC0, see assets/samples/LICENSE.md).

The output is deterministic (fixed random seed), so running it again reproduces the committed files.
Usage: python scripts/generate-drum-kit.py
"""

import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
OUT = Path(__file__).resolve().parent.parent / "assets" / "samples"


def envelope(t, decay):
    return math.exp(-t / decay)


def kick(n):
    phase = 0.0
    out = []
    for i in range(n):
        t = i / RATE
        freq = 45.0 + 110.0 * math.exp(-t / 0.04)
        phase += 2.0 * math.pi * freq / RATE
        click = 0.3 * math.exp(-t / 0.002)
        out.append((math.sin(phase) + click) * envelope(t, 0.18))
    return out


def snare(n, rng):
    out = []
    for i in range(n):
        t = i / RATE
        tone = 0.5 * math.sin(2.0 * math.pi * 190.0 * t) * envelope(t, 0.05)
        noise = 0.7 * rng.uniform(-1.0, 1.0) * envelope(t, 0.09)
        out.append(tone + noise)
    return out


def hat(n, rng, decay):
    out = []
    previous = 0.0
    for i in range(n):
        t = i / RATE
        white = rng.uniform(-1.0, 1.0)
        high = white - previous  # first-order high-pass keeps the hiss
        previous = white
        out.append(0.6 * high * envelope(t, decay))
    return out


def clap(n, rng):
    bursts = (0.0, 0.011, 0.022, 0.034)
    out = []
    for i in range(n):
        t = i / RATE
        level = 0.0
        for start in bursts:
            if t >= start:
                level = max(level, envelope(t - start, 0.008 if start < bursts[-1] else 0.12))
        out.append(rng.uniform(-1.0, 1.0) * level)
    return out


def perc(n):
    out = []
    for i in range(n):
        t = i / RATE
        freq = 520.0 + 300.0 * math.exp(-t / 0.01)
        out.append(math.sin(2.0 * math.pi * freq * t) * envelope(t, 0.06))
    return out


def write(name, samples):
    peak = max(abs(s) for s in samples) or 1.0
    scale = 0.89 / peak  # about -1 dBFS
    fade = int(0.005 * RATE)
    frames = bytearray()
    for i, s in enumerate(samples):
        tail = min(1.0, (len(samples) - 1 - i) / fade)  # no click at the end
        frames += struct.pack("<h", int(round(s * scale * tail * 32767)))
    with wave.open(str(OUT / name), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(bytes(frames))


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    rng = random.Random(34)
    write("kick.wav", kick(int(0.6 * RATE)))
    write("snare.wav", snare(int(0.35 * RATE), rng))
    write("closed-hat.wav", hat(int(0.12 * RATE), rng, 0.02))
    write("open-hat.wav", hat(int(0.5 * RATE), rng, 0.15))
    write("clap.wav", clap(int(0.4 * RATE), rng))
    write("perc.wav", perc(int(0.3 * RATE)))


if __name__ == "__main__":
    main()

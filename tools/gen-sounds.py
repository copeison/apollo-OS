#!/usr/bin/env python3
# Generate the shell's short feedback sounds (shell/qml/sounds/): synthesized here, no samples.
#   tools/gen-sounds.py
import math
import random
import struct
import wave
from pathlib import Path

RATE = 48000
OUT = Path(__file__).resolve().parent.parent / "shell" / "qml" / "sounds"


def write(name, samples):
    with wave.open(str(OUT / name), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s)) * 32767))
                               for s in samples))


def click(length_ms, tones, decay_ms, noise_ms, level, seed):
    rng = random.Random(seed)
    n = int(RATE * length_ms / 1000)
    out = []
    for i in range(n):
        t = i / RATE
        env = math.exp(-t / (decay_ms / 1000))
        s = sum(a * math.sin(2 * math.pi * f * t) for f, a in tones)
        if t < noise_ms / 1000:
            s += 0.5 * rng.uniform(-1, 1) * (1 - t / (noise_ms / 1000))
        # 1 ms fade in and out: no pops
        fade = min(1, t / 0.001, (n - i) / (RATE * 0.001))
        out.append(level * env * fade * s)
    return out


# the on-screen keyboard: a short bright tick
write("key.wav", click(30, [(3100, 0.6), (1700, 0.4)], 4.5, 2.5, 0.35, 1))
# back, Start and search: lower and softer
write("nav.wav", click(40, [(1300, 0.7), (650, 0.3)], 6.5, 2.0, 0.3, 2))

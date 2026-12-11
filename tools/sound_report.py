#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Klangbericht: liest die WAVs aus `tests/spiral_host --wav DIR` und druckt je Sound
Schwerpunkt, Bandanteile und Hüllkurve. Ohne numpy.

    python3 tools/sound_report.py build/wav
"""
import glob
import math
import os
import sys
import wave


def bands(path):
    with wave.open(path) as w:
        sr = w.getframerate()
        n = w.getnframes()
        data = w.readframes(n)
    s = [v / 32768.0 for v in memoryview(data).cast("h")]
    if len(s) < 4096:
        return None
    win = 1024
    total = [0.0, 0.0, 0.0, 0.0]
    cent = 0.0
    energy = 0.0
    for start in range(0, len(s) - win, win):
        frame = s[start:start + win]
        for k in range(win // 2):
            re = im = 0.0
            for t in range(0, win, 4):          # jedes 4. Sample: schnell genug, breit genug
                ph = 2.0 * math.pi * k * t / win
                re += frame[t] * math.cos(ph)
                im -= frame[t] * math.sin(ph)
            m = math.hypot(re, im)
            f = k * sr / win
            energy += m
            cent += m * f
            total[0 if f < 200 else 1 if f < 2000 else 2 if f < 8000 else 3] += m
    env = []
    step = len(s) // 12
    for i in range(12):
        part = s[i * step:(i + 1) * step]
        env.append(math.sqrt(sum(v * v for v in part) / max(len(part), 1)))
    return cent / max(energy, 1e-9), [b / max(energy, 1e-9) for b in total], env


def main():
    d = sys.argv[1] if len(sys.argv) > 1 else "build/wav"
    for p in sorted(glob.glob(os.path.join(d, "*.wav"))):
        b = bands(p)
        if not b:
            continue
        cent, frac, env = b
        print("%-10s Schwerpunkt %6.0f Hz  Bänder <200/%s  Hüllkurve %s" % (
            os.path.basename(p)[:-4], cent, "/".join("%.2f" % f for f in frac),
            " ".join("%.2f" % e for e in env)))


if __name__ == "__main__":
    main()

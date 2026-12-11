#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Startet SPIRAL im fm1-emu und prüft, dass die Firmware spielt.

    python3 tools/emu_test.py --emu ~/fm1-emu/fm1-emu --fwsc build/spiral.fwsc [--out build/emu]

Geprüft wird:
  1. Die Firmware bootet und schreibt ein Bild auf das LCD.
  2. PLAY startet den Start-Groove (Bass, Gitarre, Pad, Drums): das WAV ist nicht still.
  3. Ein MIDI-Note-On auf Kanal 1 klingt auf Spur 1 (Engine SPIRAL).
  4. Kein Sample klebt am Vollausschlag (kein Dauer-Clipping).

Rückgabe 0 = alle Prüfungen bestanden. Es braucht nur Python 3 und den Emulator.
"""
import argparse
import os
import struct
import subprocess
import sys
import wave


def run_emu(emu, fwsc, ms, keys, wav, snap=None, workdir=None):
    # kein --quiet: fm1-emu schreibt das WAV nur im Bericht (0.5.1)
    cmd = [os.path.abspath(emu), "--fwsc", os.path.abspath(fwsc),
           "--ms", str(ms), "--wav", os.path.abspath(wav)]
    if keys:
        cmd += ["--keys", keys]
    if snap:
        cmd += ["--snap", snap]
    r = subprocess.run(cmd, cwd=workdir, capture_output=True, text=True)
    if r.returncode != 0 and r.stderr.strip():
        print("  emulator: " + r.stderr.strip().splitlines()[-1])
    return r


def stats(path):
    with wave.open(path) as w:
        frames = w.getnframes()
        data = w.readframes(frames)
    n = len(data) // 2
    if not n:
        return frames, 0, 0.0, 0
    s = struct.unpack("<%dh" % n, data)
    peak = max(max(s), -min(s))
    rms = (sum(v * v for v in s) / n) ** 0.5
    clipped = sum(1 for v in s if v >= 32700 or v <= -32700)
    return frames, peak, rms, clipped


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--emu", required=True, help="Pfad zu fm1-emu")
    ap.add_argument("--fwsc", required=True, help="Pfad zu spiral.fwsc")
    ap.add_argument("--out", default="build/emu", help="Verzeichnis für WAV und LCD-Bilder")
    a = ap.parse_args()

    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    work = os.path.join(out, "work")          # fm1-emu writes its LCD dumps into <cwd>/work
    os.makedirs(work, exist_ok=True)
    ok = True

    def check(name, cond, info=""):
        nonlocal ok
        print(("PASS  " if cond else "FAIL  ") + name + (("  " + info) if info else ""))
        if not cond:
            ok = False

    # 1. Boot: ein Bild muss entstehen
    boot_wav = os.path.join(out, "boot.wav")
    run_emu(a.emu, a.fwsc, 1500, "0:pot:900", boot_wav, snap="1200", workdir=out)
    lcd = os.path.join(work, "lcd_1200.bmp")
    check("Boot und LCD-Bild", os.path.exists(lcd) and os.path.getsize(lcd) > 1000, lcd)

    # 2. Start-Groove: PLAY drücken, vier Sekunden rendern
    gro_wav = os.path.join(out, "groove.wav")
    run_emu(a.emu, a.fwsc, 5000, "0:pot:900,500:PLAY", gro_wav, snap="4500", workdir=out)
    frames, peak, rms, clipped = stats(gro_wav)
    check("Sequencer spielt (PLAY)", frames > 1000 and peak > 300 and rms > 30,
          "frames=%d peak=%d rms=%.0f" % (frames, peak, rms))
    check("kein Dauer-Clipping", clipped < frames // 100, "%d von %d Samples" % (clipped, frames))

    # 3. MIDI-Note auf Kanal 1: Spur 1 (SPIRAL RUST BASS)
    mid_wav = os.path.join(out, "midi.wav")
    run_emu(a.emu, a.fwsc, 2000, "0:pot:900,300:midi:903c64,900:midi:803c40", mid_wav,
            snap="1400", workdir=out)
    mframes, mpeak, mrms, _ = stats(mid_wav)
    check("MIDI-Note klingt", mpeak > 300 and mrms > 20, "peak=%d rms=%.0f" % (mpeak, mrms))
    shot = os.path.join(work, "lcd_1400.bmp")
    if os.path.exists(shot):
        check("Bild beim Spielen", os.path.getsize(shot) > 1000, shot)

    print("alle Prüfungen bestanden" if ok else "mindestens eine Prüfung ist fehlgeschlagen")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

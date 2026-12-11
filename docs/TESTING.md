# Testen

Drei Stufen, von billig nach echt.

## 1. Engine offline (Host)

```sh
sh tests/run.sh
```

Baut `tests/spiral_host.c` gegen die Engine und rendert alle zwölf Sounds durch eine feste
Phrase. Ausgabe je Sound: Peak, RMS, DC-Anteil und ein Hash. `tests/golden.txt` hält die
erwarteten Zeilen: Eine unbeabsichtigte Klangänderung lässt den Test scheitern. Nach einer
gewollten Änderung `UPDATE=1 sh tests/run.sh`.

WAVs zum Anhören und für den Klangbericht:

```sh
./build/spiral_host --wav build/wav
python3 tools/sound_report.py build/wav
```

## 2. Firmware im Emulator

```sh
python3 tools/emu_test.py --emu ~/fm1-emu/fm1-emu --fwsc build/spiral.fwsc
```

Prüfungen: Die Firmware bootet und schreibt ein LCD-Bild, **PLAY** startet den Start-Groove
(nicht still, kein Dauer-Clipping), eine MIDI-Note auf Kanal 1 klingt auf Spur 1. WAVs und
LCD-Bilder landen in `build/emu/`.

Der Emulator ist [fm1-emu](https://github.com/joakimeriksson/fm1-emu) (MIT). Fertige Binaries
gibt es in dessen Releases; `fm1-emu` braucht kein Audio-Gerät, `fm1-live` schon.

Von Hand:

```sh
fm1-emu --fwsc build/spiral.fwsc --ms 5000 --keys '0:pot:900,500:PLAY' \
        --wav build/emu/groove.wav --snap 4500
```

`--keys`-Syntax: `ms:TASTE` (`PLAY`, `REC`, `PRESETS`, …), `ms-ms:n7` (Note halten),
`ms:enc6:+1` (Preset-Regler), `ms:midi:903c64` (MIDI IN), `ms:pot:900` (MASTER).

## 3. Auf dem Gerät

`build/spiral.fwsc` über den Web-Installer oder `tools/fm1_install.py` aus dem Felucca-Baum
installieren. Danach: PLAY, Hören, Regler prüfen. Ein Firmware-Wechsel ist immer ein Risiko;
der Weg zurück (offizielle V15/V16, Recovery mit OCT− und OCT+ beim Einschalten) bleibt offen.

## Was die Tests nicht können

Hören. Die Tests prüfen Pegel, Hüllkurven, Spektren und dass nichts stumm bleibt oder klebt.
Ob ein Sound trifft, entscheidet das Ohr.

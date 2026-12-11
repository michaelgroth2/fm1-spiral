<img src="assets/logo.svg" alt="SPIRAL" width="96" height="96" align="right">

# SPIRAL — Firmware für den M-VAVE FM-1

SPIRAL ist eine Firmware für den Pocket-Synth **M-VAVE FM-1**. Sie ist für Musik im Stil von
Nine Inch Nails gebaut: industrielle Bässe, verstärkte Gitarren, Metall-Percussion, Flächen und
ein Step-Sequencer, mit dem daraus Songs werden.

**Status: v0.1.0.** Der Kern ist eine Engine, die es so nicht gibt (`SPIRAL`), dazu zwölf
Factory-Sounds, sieben Sequencer-Patterns und ein Start-Groove: Nach dem Einschalten spielt
**PLAY** sofort einen Takt in E-Moll, ohne ein Projekt zu laden.

**Installieren:** [index.html](index.html) im Browser öffnen (Chrome oder Edge), FM-1 per
USB anschließen, *Installieren* drücken. Als GitHub-Pages-Seite: Settings → Pages → Branch
`main`, Ordner `/`. Das fertige Paket liegt auch als
[dist/spiral.fwsc](dist/spiral.fwsc) im Repo (610 KB, Prüfsumme in
[dist/SHA256SUMS](dist/SHA256SUMS)). Kurzanleitung für das Gerät:
[docs/GUIDE.md](docs/GUIDE.md).

> **Keine fremden Aufnahmen.** Alle Sounds sind synthetisiert (FM, Feedback, Rauschen, Filter,
> Verzerrer). Es sind keine Samples, keine Aufnahmen und keine Songdaten von Nine Inch Nails
> enthalten. Der Name der Band steht nur für die Klangidee. „Nine Inch Nails“ ist eine Marke der
> Rechteinhaber; dieses Projekt hängt nicht mit der Band zusammen.

## Was drin ist

* **Engine `SPIRAL`** (neu, `firmware/src/eng_spiral.c`): zwei Operatoren FM mit Rückkopplung,
  Pitch-Drop am Notenanfang, Rauschquelle, Filter, Drive und DC-Sperre. Acht Regler: RATIO, FM,
  FB, TONE, GRIT, DROP, SUB, NOISE.
* **12 Factory-Sounds**: RUST BASS, PIG IRON, SUBFLOOR, CHUG, RIFF, SCRAPE, SIREN, RIOT, WIRE,
  SHEET, ANVIL, GLASS. Siehe [docs/SOUNDS.md](docs/SOUNDS.md).
* **Step-Sequencer**: vier Spuren, je 64 Schritte in 16er-Seiten, Akzente, Slides, Ties,
  Wahrscheinlichkeit, Ratchets, Parameter-Locks, Song-Kette (das bringt die Basis mit).
* **Start-Groove**: die vier Spuren starten mit Bass, Gitarre, Pad und Drums auf den Patterns
  14–20 (`IND BS`, `IND GT`, `IND SB`, `IND MT`, `IND LD`, `IND PD`, `IND BT`). Siehe
  [docs/SEQUENCER.md](docs/SEQUENCER.md).
* **Alles, was die Basis kann**: USB-/DIN-/BLE-MIDI, Tempo, Effekte (Distortion, Chorus, Delay,
  Reverb), Projekte und Presets im Flash, Update über USB.

## Bauen

```sh
sh tools/bootstrap.sh          # holt Felucca 1.8.4, patcht, baut -> build/spiral.fwsc
sh tools/release.sh            # kopiert build/ nach dist/ und schreibt dist/SHA256SUMS
```

Der gebaute Stand liegt fertig in `dist/` (SPIRAL `v0.1.0`, Identity `FM-1_951`). Der
Workflow `.github/workflows/build.yml` baut ihn bei jedem Push auf `main` neu und schreibt ihn
dorthin.

Es braucht Linux x86-64 (oder macOS mit Docker), die JieLi-Toolchain, das AC79-SDK und Pillow.
Details: [docs/BUILD.md](docs/BUILD.md).

## Testen

```sh
sh tests/run.sh                                   # Engine offline: alle 12 Sounds, Hashes
node tests/installer_host.mjs                     # Installer liest dist/spiral.fwsc richtig
python3 tools/emu_test.py --emu ~/fm1-emu --fwsc build/spiral.fwsc
```

Der letzte Befehl startet die Firmware im Emulator
[fm1-emu](https://github.com/joakimeriksson/fm1-emu), spielt den Start-Groove und prüft, dass
Audio herauskommt. Details: [docs/TESTING.md](docs/TESTING.md).

## Dateien in diesem Repository

| Datei | Inhalt |
| --- | --- |
| `index.html`, `web/installer.js` | Installer-Seite für den Browser (WebMIDI) |
| `assets/logo.svg` | Logo der Firmware |
| `dist/spiral.fwsc` | gebautes Update-Paket (Identity `FM-1_951`) |
| `dist/spiral.bin` | die App allein, für den Emulator |
| `docs/GUIDE.md` | Benutzerführung: installieren, spielen, Songs bauen |
| `docs/` | Bauen, Sounds, Sequencer, Testen |

## Auf dem Gerät

`dist/spiral.fwsc` mit [index.html](index.html) oder mit `tools/fm1_install.py` aus dem
Felucca-Baum installieren. Ein Firmware-Wechsel geschieht auf eigene Gefahr: Projekte und
Presets vorher sichern.

## Herkunft und Lizenz

SPIRAL baut auf [Felucca](https://github.com/hugelton/Felucca) 1.8.4 von Leo Kuroshita
(Hügelton Instruments) auf: Hardware-Schicht, UI, Sequencer, MIDI, Flash und Update-Weg kommen
von dort. Dieses Repository enthält nur die Änderungen und die neuen Sounds, als Patch plus
eigene Dateien. Felucca und damit auch SPIRAL stehen unter **GPL-3.0-only**; siehe
[LICENSING.md](LICENSING.md).

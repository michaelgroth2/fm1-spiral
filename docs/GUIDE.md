# Benutzerführung

Kurzanleitung für den FM-1 mit SPIRAL. Die Sounds stehen in [SOUNDS.md](SOUNDS.md), der
Sequencer in [SEQUENCER.md](SEQUENCER.md).

## Installieren

1. FM-1 mit einem USB-Datenkabel an den Rechner stecken.
2. `index.html` aus diesem Repository im Browser öffnen (GitHub Pages) oder lokal starten:
   `python3 -m http.server` im Hauptordner, dann <http://localhost:8000>.
   Nur Chrome und Edge können das Update schreiben.
3. **Installieren** drücken und MIDI erlauben. Warten, bis „Fertig“ steht.
4. Ohne Browser: `python3 tools/fm1_install.py dist/spiral.fwsc` aus dem Felucca-Baum.

Kabel während des Schreibens nicht abziehen. Vorher Projekte und Sounds sichern.
Der Weg zurück: die unveränderte offizielle V15/V16-Datei von M-VAVE auf derselben Seite
installieren.

## Die ersten fünf Minuten

| Schritt | Was du tust | Was du hörst |
| --- | --- | --- |
| 1 | Einschalten | Startbild „SPIRAL“ |
| 2 | **PLAY** | ein Takt in E-Moll, 120 BPM, vier Spuren |
| 3 | **SELECT** | nächste Spur wählen (1 Bass, 2 Gitarre, 3 Pad, 4 Drums) |
| 4 | **PRESETS** und Regler drehen | anderen Sound der Engine SPIRAL wählen |
| 5 | **EDIT** | die acht Regler der Engine: RATIO, FM, FB, TONE, GRIT, DROP, SUB, NOISE |
| 6 | **PLAY** erneut | Stopp |

Tempo: globaler Regler, 30–300 BPM. Master-Lautstärke: Regler MASTER.

## Regler am Klang

| Regler | Wirkung | Für |
| --- | --- | --- |
| RATIO | Verhältnis Modulator zu Träger | hell/dumpf, metallisch |
| FM | Modulationsindex | Härte, Rasp |
| FB | Rückkopplung | rau, schreiend |
| TONE | Tiefpass | dunkel bis offen |
| GRIT | Verzerrer | Gitarre, Bass |
| DROP | Tonhöhe stürzt am Notenanfang | Anschlag, Palm Mute, Sirene |
| SUB | Sinus eine Oktave tiefer | Fundament |
| NOISE | Rauschen | Metall, Nebengeräusch |

Ein Preset ist ein Startpunkt. Dreh die Regler und speichere mit **SAVE**.

## Einen Song bauen

1. Drums zuerst: Spur 4, Pattern `IND BT` (Kick auf der Viertel, Snare auf 2 und 4).
2. Bass: Spur 1, `SPIRAL RUST BASS` mit Pattern `IND BS`.
3. Gitarre: Spur 2, `SPIRAL CHUG` mit `IND GT`, Distortion auf die Spur legen.
4. Fläche: Spur 3, `FM6 PAD` mit `IND PD`.
5. Abschnitte: Projekte A–D oder die Song-Kette. Intro, Strophe, Refrain, Break.

Speichern: **SAVE**. Projekt wechseln: **LOAD**.

## Tasten am Gerät

| Taste | Wirkung |
| --- | --- |
| PLAY | Start und Stopp des Sequencers |
| REC | Aufnahme von Noten in die Spur |
| SELECT | Spur wählen |
| PRESETS | Soundliste der Spur |
| EDIT | Engine-Regler der Spur |
| SAVE / LOAD | Projekt speichern und laden |
| OCT− / OCT+ | Oktave; beim Einschalten halten = Recovery |

Die übrigen Funktionen — Effekte, MIDI, Song-Kette, Parameter-Locks — sind die von Felucca
und in deren Handbuch beschrieben.

## Wenn nichts klingt

* Master-Regler und Spur-Lautstärke prüfen.
* Ist eine Spur stumm geschaltet (MUTE)?
* Steckt ein Kopfhörer oder USB-Gerät, das den Ton übernimmt?
* Nach einem Update: Gerät aus- und wieder einschalten.

## Risiko

SPIRAL ist eine fremde Firmware. Ein Update kann fehlschlagen. Dann hilft der Recovery-Modus
(beim Einschalten **OCT−** und **OCT+** halten) und die offizielle Datei von M-VAVE.
Benutzung auf eigene Gefahr.

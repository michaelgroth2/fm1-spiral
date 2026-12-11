# Bauen

SPIRAL ist ein Patch auf [Felucca](https://github.com/hugelton/Felucca) **1.8.4**
(Commit `a099e112dafc1654127ad5c9e560257dd0d31159`). `tools/bootstrap.sh` holt diesen Stand,
kopiert die SPIRAL-Engine hinein, wendet die zwei Patches an und baut das Paket.

```sh
git clone https://github.com/michaelgroth2/fm1-spiral.git
cd fm1-spiral
sh tools/bootstrap.sh
-> build/spiral.fwsc      (Update-Paket, Identity FM-1_951)
-> build/spiral.bin       (die App allein, für fm1-emu --bin)
```

Die Skripte liegen ohne Ausführungsrecht im Repository; `sh tools/bootstrap.sh` oder einmalig
`chmod +x tools/*.sh tests/run.sh` löst das.

## Was der Rechner braucht

| Was | Woher |
| --- | --- |
| Linux x86-64 (macOS: Docker mit `linux/amd64`) | — |
| JieLi-Toolchain (clang 4.0.1 für pi32v2) | `tools/get_toolchain.sh` aus Felucca; Standard `~/.jieli/toolchain` |
| JieLi AC79-SDK `AC79NN_SDK_V1.2.1_2023-12-13` | `git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK` |
| Python 3 mit Pillow und fontTools | `pip install Pillow fonttools` |
| Git mit Submodul-Unterstützung | — |

Die Umgebungsvariablen `JIELI_TOOLCHAIN`, `AC79_SDK` und `PYTHON` überschreiben die Standardwerte.

## Ohne Raqm

Die Schrift-Rasterung von Felucca nutzt Raqm (Kerning, Ziffernbreite). Fehlt die Bibliothek,
bricht der Build ab. Patch `0002-build-without-raqm.patch` lässt den Build dann ohne Kerning
laufen: Die Firmware startet und klingt gleich, nur die Schrift sitzt minimal anders. Wer Raqm
hat (z. B. `apt install libraqm0`), kann den Patch weglassen.

## Patches

| Datei | Inhalt |
| --- | --- |
| `0001-spiral-engine-factory-set-and-identity.patch` | Engine 14 registrieren, Namen „SPIRAL“, Start-Groove, Patterns 14–20, Splash, Version, Paket-Identity |
| `0002-build-without-raqm.patch` | Build ohne Raqm (siehe oben) |

Die Engine selbst ist keine Patch-Datei, sondern liegt in `firmware/src/eng_spiral.c` und wird
von `bootstrap.sh` in den Felucca-Baum kopiert.

## Bauzeit

Auf einem 2-Kern-Rechner etwa 1–2 Minuten (Schriften, Wellenformen, C-Kompilierung, Linken,
Paket). Ausgabe am Ende:

```
app      build/felucca.bin   ~515 KB
loader   build/loader/ota.bin
package  build/felucca.fwsc  ~610 KB, identity FM-1_951
```

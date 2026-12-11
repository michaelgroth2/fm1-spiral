# Lizenzen und Herkunft

## SPIRAL

Copyright (C) 2026 SPIRAL contributors.

SPIRAL ist freie Software unter der **GNU General Public License, Version 3, „only“**
(GPL-3.0-only). Der vollständige Lizenztext liegt im Felucca-Baum, den `tools/bootstrap.sh`
holt (`build/felucca/LICENSE`), und unter <https://www.gnu.org/licenses/gpl-3.0.txt>.

Es gilt: Wer SPIRAL weitergibt — als Quelltext oder als gebautes Paket —, gibt es unter
GPL-3.0 weiter und legt den Quelltext offen.

## Felucca

Dieses Projekt ist eine Abwandlung von **Felucca** 1.8.4, Copyright (C) 2026 Leo Kuroshita
(@kurogedelia), Hügelton Instruments, GPL-3.0-only:
<https://github.com/hugelton/Felucca>.

Es enthält keine Felucca-Quellen, sondern nur einen Patch darauf und eigene Dateien. Der Patch
trägt die Lizenzköpfe von Felucca weiter.

## Felucca-BSP und Felucca-Engines

* `felucca-bsp` (Hardware-Schicht): MPL-2.0.
* `Felucca-Engines` (ANALOG, PHASE, LOFI, NOISE, TRIO, WHEEL, …): MIT.

Beide sind Submodule von Felucca und werden von `bootstrap.sh` mitgeholt. Die Engine SPIRAL ist
eigener Code (GPL-3.0-only) und nutzt nur die gemeinsamen Tabellen und Helfer aus
`Felucca-Engines` (`felucca_engine.h`, `dsp.c`).

## AC79-SDK

Das Update-Paket enthält Dateien aus dem JieLi-AC79-SDK (Apache-2.0): `uboot.boot`,
`cfg_tool.bin`, `cfg/eq_cfg_hw.bin`. Deren Lizenz und Hinweise reisen mit dem Paket.

## Musik und Marken

* Keine Aufnahmen, Samples oder Songdaten von Nine Inch Nails. Alle Sounds sind synthetisiert.
* „Nine Inch Nails“ ist eine Marke der jeweiligen Rechteinhaber. Dieses Projekt ist kein
offizielles Produkt der Band und hängt nicht mit ihr zusammen.
* „M-VAVE“ und „FM-1“ sind Marken der M-VAVE bzw. ihrer Inhaber. SPIRAL ist nicht von M-VAVE
  unterstützt.

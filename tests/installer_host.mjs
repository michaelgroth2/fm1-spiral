// SPDX-License-Identifier: GPL-3.0-only
// Prüft ohne Gerät: Die Installer-Seite liest das Paket in dist/spiral.fwsc richtig.
//   node tests/installer_host.mjs
import { readFileSync } from "node:fs";
import { productOf, logicalImage, pack7, unpack7 } from "../web/installer.js";

const fwsc = new Uint8Array(readFileSync(new URL("../dist/spiral.fwsc", import.meta.url)));
const product = productOf(fwsc);
const image = logicalImage(fwsc);

let bad = 0;
const check = (ok, msg) => {
  console.log(`${ok ? "ok  " : "FAIL"} ${msg}`);
  if (!ok) bad++;
};

check(product === "FM-1_951", `Paket-Identity ist FM-1_951 (gelesen: ${product || "leer"})`);
check(image.length === fwsc.length - 20, `Update-Bild ist ${image.length} B (Paket ${fwsc.length} B)`);
check(image.length > 500000 && image.length < 800000, "Update-Bild hat die Größe einer FM-1-App");

// 7-Bit-Packung ist verlustfrei
const probe = new Uint8Array(600).map((_, i) => (i * 37) & 0xFF);
check(pack7(probe).every((b) => b < 0x80), "pack7 erzeugt nur 7-Bit-Werte");
check(Buffer.compare(Buffer.from(unpack7(pack7(probe))), Buffer.from(probe)) === 0, "unpack7(pack7(x)) == x");

if (bad) {
  console.log(`FEHLER: ${bad} Prüfungen fehlgeschlagen`);
  process.exit(1);
}
console.log("ok: Installer-Daten in Ordnung");

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Engine-Test offline: rendert alle zwölf SPIRAL-Sounds auf dem Host und vergleicht die Zeilen
# (Peak, RMS, DC, Hash) mit tests/golden.txt. Ändert sich ein Sound absichtlich:
#   UPDATE=1 ./tests/run.sh
#
#   ./tests/run.sh [FELUCCA-CHECKOUT]
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(dirname "$HERE")
FELUCCA=${1:-${FELUCCA:-$ROOT/build/felucca}}
CC=${CC:-cc}

[ -f "$FELUCCA/firmware/src/eng_spiral.c" ] || {
    echo "run.sh: kein Felucca-Checkout in $FELUCCA (erst tools/bootstrap.sh)"; exit 1; }

mkdir -p "$ROOT/build"
python3 "$FELUCCA/firmware/engines/tools/gen_engine_tables.py" "$ROOT/build/fe_tables.h" >/dev/null
"$CC" -O2 -std=c99 -Wall -Wextra -Wno-unused-function -I "$ROOT/build" \
    -I "$FELUCCA/firmware/engines/src" \
    -DSPIRAL_ENGINE="\"$ROOT/firmware/src/eng_spiral.c\"" \
    -o "$ROOT/build/spiral_host" "$ROOT/tests/spiral_host.c"
"$ROOT/build/spiral_host" > "$ROOT/build/renders.txt"
if [ "${UPDATE:-0}" = 1 ]; then
    cp "$ROOT/build/renders.txt" "$HERE/golden.txt"
    echo "tests/golden.txt neu geschrieben ($(grep -c . "$HERE/golden.txt") Sounds)"
    exit 0
fi
if diff -u "$HERE/golden.txt" "$ROOT/build/renders.txt"; then
    echo "ok: $(grep -c . "$HERE/golden.txt") Sounds wie in tests/golden.txt"
else
    echo "FEHLER: die Renders weichen von tests/golden.txt ab"
    exit 1
fi

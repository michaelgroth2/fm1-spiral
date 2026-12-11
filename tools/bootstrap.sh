#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Holt Felucca 1.8.4 (fester Commit), kopiert die SPIRAL-Engine hinein, wendet die Patches an
# und baut das Update-Paket.
#
#   ./tools/bootstrap.sh [ARBEITSVERZEICHNIS]
#
# Umgebung:
#   FELUCCA      vorhandener Felucca-Checkout (dann wird nicht geklont, aber gepatcht)
#   JIELI_TOOLCHAIN   JieLi-Toolchain (Standard: ~/.jieli/toolchain)
#   AC79_SDK          JieLi-AC79-SDK   (Standard: ~/fw-AC79_AIoT_SDK)
#   PYTHON            Python mit Pillow und fontTools (Standard: python3)
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=${1:-$ROOT/build/felucca}
JIELI_TOOLCHAIN=${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}
AC79_SDK=${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}
PYTHON=${PYTHON:-python3}
FELUCCA_REF=v1.8.4
FELUCCA_SHA=a099e112dafc1654127ad5c9e560257dd0d31159

[ -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang" ] || {
    echo "bootstrap: keine Toolchain in $JIELI_TOOLCHAIN (tools/get_toolchain.sh aus Felucca holt sie)"; exit 1; }
[ -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ] || {
    echo "bootstrap: kein AC79-SDK in $AC79_SDK"; exit 1; }

if [ -n "$FELUCCA" ]; then
    WORK=$FELUCCA
    echo "bootstrap: benutze $WORK"
else
    if [ ! -d "$WORK/.git" ]; then
        echo "bootstrap: klone Felucca $FELUCCA_REF nach $WORK"
        mkdir -p "$(dirname "$WORK")"
        git clone --branch "$FELUCCA_REF" --recurse-submodules https://github.com/hugelton/Felucca.git "$WORK"
    fi
    GOT=$(git -C "$WORK" rev-parse HEAD)
    [ "$GOT" = "$FELUCCA_SHA" ] || {
        echo "bootstrap: Felucca ist $GOT, erwartet $FELUCCA_SHA (Checkout mit passendem Stand)"; exit 1; }
fi

cp "$ROOT/firmware/src/eng_spiral.c" "$WORK/firmware/src/eng_spiral.c"
for p in "$ROOT"/patches/0*.patch; do
    echo "bootstrap: $(basename "$p")"
    git -C "$WORK" apply --whitespace=nowarn "$p"
done

echo "bootstrap: baue"
( cd "$WORK" && JIELI_TOOLCHAIN="$JIELI_TOOLCHAIN" AC79_SDK="$AC79_SDK" PYTHON="$PYTHON" ./build.sh )

mkdir -p "$ROOT/build"
cp "$WORK/build/felucca.fwsc" "$ROOT/build/spiral.fwsc"
cp "$WORK/build/felucca.bin" "$ROOT/build/spiral.bin"
echo "bootstrap: fertig -> $ROOT/build/spiral.fwsc"

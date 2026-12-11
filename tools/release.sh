#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Kopiert den gebauten Stand nach dist/ (dort liegt er im Repo) und schreibt die Prüfsummen.
#   sh tools/release.sh
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
[ -f "$ROOT/build/spiral.fwsc" ] || { echo "release: build/spiral.fwsc fehlt (erst tools/bootstrap.sh)"; exit 1; }
mkdir -p "$ROOT/dist"
cp "$ROOT/build/spiral.fwsc" "$ROOT/build/spiral.bin" "$ROOT/dist/"
( cd "$ROOT/dist" && sha256sum spiral.fwsc spiral.bin > SHA256SUMS )
echo "release: dist/spiral.fwsc $(wc -c < "$ROOT/dist/spiral.fwsc") B"
cat "$ROOT/dist/SHA256SUMS"

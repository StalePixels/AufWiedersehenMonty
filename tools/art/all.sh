#!/bin/sh
# Paints every picture, then makes the palettes and the masks. PYTHON has Pillow.
set -e
cd "$(dirname "$0")/../.."
: "${PYTHON:=python3}"
for p in tiles cast loading backdrops; do "$PYTHON" "tools/art/$p.py"; done
tools/masks.py palette world art/parts/rod.png
tools/masks.py palette cast art/cast/p0.png
tools/masks.py palette shades art/tiles/t0.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check

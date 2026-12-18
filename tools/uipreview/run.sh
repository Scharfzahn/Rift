#!/bin/sh
# Renders Rift's UI screens on a PC: ./run.sh [outdir]
cd "$(dirname "$0")" || exit 1
OUT="${1:-out}"
g++ -std=gnu++17 -O1 -I../hostcheck -I../../overlay/src -o uipreview.bin uipreview.cpp || exit 1
./uipreview.bin > "$OUT.ops" && python3 -I render.py "$OUT.ops" "$OUT"

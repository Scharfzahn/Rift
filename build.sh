#!/usr/bin/env bash
# Baut die Rift-Firmware.
#
#   ./build.sh            -> M5StickS3             (dist/Rift-M5StickS3.bin)
#   ./build.sh cplus2     -> M5StickC Plus2        (dist/Rift-M5StickCPlus2.bin)
#   ./build.sh tembed     -> LilyGO T-Embed CC1101 / CC1101 Plus (dist/Rift-TEmbed-CC1101.bin)
#
# 1. holt Bruce in der gepinnten Version (BRUCE_COMMIT) samt Submodulen
# 2. kopiert das Rift-Overlay darueber und wendet die Patches an
# 3. baut Firmware + Dateisystem-Image (IR-Datenbanken) mit PlatformIO und legt die zusammengefuehrte
#    .bin in dist/ ab
#
# Voraussetzungen: git, python3, platformio (pip install platformio esptool intelhex requests),
# unter Linux ausserdem gcc-multilib (Bruce erzeugt damit die JS-Header).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="${RIFT_WORK:-$HERE/build}"
SRC="$WORK/bruce"
COMMIT="$(tr -d '[:space:]' < "$HERE/BRUCE_COMMIT")"

TARGET="${1:-sticks3}"
case "$TARGET" in
  sticks3) ENV=rift;        CHIP=esp32s3; PARTS=custom_8Mb.csv;  OUT=Rift-M5StickS3.bin ;;
  cplus2)  ENV=rift-cplus2; CHIP=esp32;   PARTS=custom_8Mb.csv;  OUT=Rift-M5StickCPlus2.bin ;;
  tembed)  ENV=rift-tembed; CHIP=esp32s3; PARTS=custom_16Mb.csv; OUT=Rift-TEmbed-CC1101.bin ;;
  *) echo "Unbekanntes Geraet: $TARGET (sticks3, cplus2 oder tembed)"; exit 1 ;;
esac

if [ ! -d "$SRC/.git" ]; then
  mkdir -p "$SRC"
  git -C "$SRC" init -q
  git -C "$SRC" remote add origin https://github.com/brucedevices/firmware
fi
git -C "$SRC" fetch -q --depth 1 origin "$COMMIT"
git -C "$SRC" checkout -q -f "$COMMIT"
git -C "$SRC" clean -fdq -e .pio
git -C "$SRC" submodule update --init --depth 1

cp -r "$HERE/overlay/." "$SRC/"
for p in "$HERE"/patches/*.patch; do
  git -C "$SRC" apply "$p"
done

# Universal-Remote-Datenbanken kommen ins LittleFS-Dateisystem im Flash (laeuft so auch ohne SD-Karte)
rm -rf "$SRC/data"
mkdir -p "$SRC/data"
cp -r "$HERE/sd_card/RiftIR" "$SRC/data/RiftIR"

( cd "$SRC" && pio run -e "$ENV" && pio run -e "$ENV" -t buildfs )

# Offset der Dateisystem-Partition aus der Partitionstabelle lesen
FS_OFFSET="$(python3 - "$SRC/$PARTS" <<'PY'
import csv, sys
for row in csv.reader(open(sys.argv[1])):
    cols = [c.strip() for c in row]
    if len(cols) >= 5 and not cols[0].startswith("#") and cols[2].lower() == "spiffs":
        print(cols[3]); break
PY
)"
[ -n "$FS_OFFSET" ] || { echo "Dateisystem-Partition nicht gefunden"; exit 1; }

# App (inkl. Bootloader + Partitionstabelle) und Dateisystem-Image zu einer flashbaren Datei zusammenfuehren
mkdir -p "$HERE/dist"
( cd "$SRC" && python3 -m platformio pkg exec -p tool-esptoolpy -- esptool.py --chip "$CHIP" merge-bin \
    --output "$HERE/dist/$OUT" \
    0x0 "$SRC/Bruce-$ENV.bin" \
    "$FS_OFFSET" "$SRC/.pio/build/$ENV/littlefs.bin" )
echo "Fertig: $HERE/dist/$OUT (Dateisystem bei $FS_OFFSET)"

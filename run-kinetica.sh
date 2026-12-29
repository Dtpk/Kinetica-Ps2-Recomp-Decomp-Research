#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export LD_LIBRARY_PATH="$PWD/build/native-kinetica/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PS2_WINDOW_TITLE="${PS2_WINDOW_TITLE:-Kinetica}"

DISC=""
# prefer dvd/ folder, then explicit fallbacks
for c in dvd/*.iso dvd/*.bin dvd/*.chd games/kinetica/disc.iso ../../kinetica.iso ../kinetica.iso kinetica.iso; do
  if [ -r "$c" ]; then DISC="$c"; break; fi
done

# allow --disc override from args
DISC_SET=0
for a in "$@"; do [ "$a" = "--disc" ] && DISC_SET=1; done

if [ "$DISC_SET" = 0 ] && [ -z "$DISC" ]; then
  echo "No disc image found." >&2
  echo "Put kinetica.iso in ./dvd/ or run: $0 --window --disc /full/path/to/kinetica.iso" >&2
  exit 1
fi

if [ "$DISC_SET" = 1 ]; then
  exec ./build/native-kinetica/ps2run \
    games/kinetica/disc/SCUS_971.32 \
    --memcard games/kinetica/kinetica.ps2 \
    --game-dir games/kinetica \
    "$@"
else
  echo "[run-kinetica] using disc: $DISC" >&2
  exec ./build/native-kinetica/ps2run \
    games/kinetica/disc/SCUS_971.32 \
    --disc "$DISC" \
    --memcard games/kinetica/kinetica.ps2 \
    --game-dir games/kinetica \
    --window \
    "$@"
fi

#!/bin/bash
# Exercise the physical controls in the game. Optional --film saves all
# 1260 viewport images or 3630 with --loop. Use an empty target to detect stale frames.
set -euo pipefail
cd "$(dirname "$0")/.."
root="${UE_ROOT:-/Volumes/SamsungT7Blue/anish/UE_5.9}"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
destination="${WHARF_CAPTURE_ROOT:-$PWD/BuildOutput/Wharf}"
mkdir -p "$destination"
target="$(mktemp -d "$(cd "$destination" && pwd -P)/tour.XXXXXX")"
export BREAKWATER_TOUR_DIRECTORY="$target"
echo "$target"
expected=42
success='Wharf drive and walk complete'
loop=0
if [[ "${1:-}" == --loop ]]; then
  shift
  expected=121
  success='Wharf free drive complete'
  loop=1
fi
if [[ "${1:-}" == --frames ]]; then
  first="${2:-}"
  end="${3:-}"
  if ! [[ "$first" =~ ^(0|[1-9][0-9]*)$ && "$end" =~ ^[1-9][0-9]*$ ]] ||
     (( first >= end || end > expected * 30 )); then
    echo "Use --frames FIRST END with a nonempty zero-based range, excluding END." >&2
    exit 2
  fi
  shift 3
  expected=$((end - first))
  set -- -WharfFilm "-WharfFirst=$first" "-WharfEnd=$end" "$@"
elif [[ "${1:-}" == --film ]]; then
  shift
  expected=$((30 * expected))
  set -- -WharfFilm "$@"
fi
if (( loop )); then set -- -WharfLoop "$@"; fi
# For a long take, skip redundant Insights screenshot compression. BMP
# trades disk space for a faster lossless capture. PNG remains the default.
ext=png
if [[ "${WHARF_BITMAP:-0}" == 1 ]];then
  ext=bmp
  set -- -WharfBitmap "$@"
fi
touch "$target/start"
"$editor" "$PWD/Breakwater.uproject" -game -WharfTour -trace=frame -unattended -nop4 -NoSound -RenderOffscreen \
  -windowed "-ResX=${WHARF_WIDTH:-1440}" "-ResY=${WHARF_HEIGHT:-810}" "-LocalDataCachePath=${root%/*}/BreakwaterCache" "-abslog=$target/game.log" "$@"
grep -q 'Wharf illumination 5/5 layers' "$target/game.log"
grep -q "$success" "$target/game.log"
test "$target/Wharf.s16le" -nt "$target/start"
count="$(find "$target" -name "Play-*.$ext"|wc -l)"
test "$count" -eq "$expected"
grep 'Wharf control sample' "$target/game.log" |tail -3

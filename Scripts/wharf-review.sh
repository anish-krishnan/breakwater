#!/bin/bash
# Run the actual game through the editor renderer. Not a device benchmark.
set -euo pipefail
cd "$(dirname "$0")/.."
root="${UE_ROOT:-/Volumes/SamsungT7Blue/anish/UE_5.9}"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
mkdir -p BuildOutput/Wharf
target="$(mktemp -d "$PWD/BuildOutput/Wharf/review.XXXXXX")"
echo "$target"
touch "$target/start"
"$editor" "$PWD/Breakwater.uproject" -game -WharfReview -unattended -nop4 -NoSound -RenderOffscreen \
  -windowed -ResX=1440 -ResY=810 "-LocalDataCachePath=${root%/*}/BreakwaterCache" "-abslog=$target/game.log" "$@"
grep -q 'Wharf illumination 5/5 layers' "$target/game.log"
grep -q 'Wharf review complete' "$target/game.log"
# Validate each camera independently so a partial or stale batch fails.
views=$(sed -En 's/^[[:space:]]*\{TEXT\("([[:alnum:]_]+)"\),.*$/\1/p' Source/Breakwater/WharfReview.inl)
test "$(printf '%s\n' "$views" | head -1)" = Drive
test "$(printf '%s\n' "$views" | tail -1)" = Overview
for view in $views; do
    test -s "Saved/Wharf-$view.png"
    test "Saved/Wharf-$view.png" -nt "$target/start"
    cp "Saved/Wharf-$view.png" "$target/$view.png"
done

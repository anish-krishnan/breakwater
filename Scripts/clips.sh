#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput
vpx="${UE_ROOT:-/Volumes/SamsungT7Blue/anish/UE_5.9}/Engine/Source/ThirdParty/libvpx/libvpx-1.14.1"
xcrun clang++ -std=c++17 -O3 -fobjc-arc -ISource/Breakwater -I"$vpx/include" \
    -framework Foundation -framework CoreGraphics -framework ImageIO Scripts/Clips.mm \
    "$vpx/lib/Mac/libvpx.a" -o BuildOutput/Clips
BuildOutput/Clips Saved "${1:-BuildOutput/Breakwater-Interactions.webm}" "${@:2}"

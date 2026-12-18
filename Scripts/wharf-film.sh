#!/bin/bash
# Build the native encoder and write a new movie from a --film run.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput
xcrun clang++ -std=c++17 -O2 -fobjc-arc -fmodules "-fmodules-cache-path=$PWD/BuildOutput/ModuleCache" \
  -framework AVFoundation -framework CoreMedia -framework CoreVideo -framework Foundation \
  -framework CoreGraphics -framework ImageIO Scripts/WharfFilm.mm -o BuildOutput/wharf-film
BuildOutput/wharf-film "$@"

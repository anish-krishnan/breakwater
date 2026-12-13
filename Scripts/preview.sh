#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput
args=(-O2 -std=c++17 -fobjc-arc -fmodules "-fmodules-cache-path=$PWD/BuildOutput/ModuleCache" -Wno-deprecated-declarations -framework SceneKit -framework QuartzCore -framework Foundation Preview/Preview.mm)
if [[ "${1:-}" == ios ]]; then
 xcrun --sdk iphoneos clang++ -isysroot "$(xcrun --sdk iphoneos --show-sdk-path)" -target arm64-apple-ios17.0 "${args[@]}" -framework UIKit -o BuildOutput/Preview-iOS
else
 xcrun clang++ "${args[@]}" -framework AppKit -o BuildOutput/Preview-Mac
 app=BuildOutput/Breakwater.app
 mkdir -p "$app/Contents/MacOS"
 cp Preview/MacInfo.plist "$app/Contents/Info.plist"
 cp BuildOutput/Preview-Mac "$app/Contents/MacOS/Breakwater"
 codesign --force --sign - "$app"
 if [[ "${1:-}" != build ]]; then open "$app"; fi
fi

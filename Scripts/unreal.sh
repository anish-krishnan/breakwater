#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
ssd="/Volumes/SamsungT7Blue/anish/UE_5.9"
root="${UE_ROOT:-$ssd}"
if [[ -z "${UE_ROOT:-}" && ! -d "$ssd" && -d "/Users/Shared/Epic Games/UE_5.9" ]]; then
  root="/Users/Shared/Epic Games/UE_5.9"
fi
build="$root/Engine/Build/BatchFiles/Mac/Build.sh"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
project="$PWD/Breakwater.uproject"
mode="${1:-play}"
case "$mode" in
  play|harbor|build|ios|check) ;;
  benchmark)
    seconds="${2:-1200}"
    [[ "$seconds" =~ ^[1-9][0-9]*$ ]] || { echo "Expected duration in seconds" >&2; exit 1; }
    ;;
  *) echo "Usage: $0 [check|build|play|harbor|benchmark [seconds]|ios]" >&2; exit 1 ;;
esac
echo "Unreal Engine: $root"
if [[ ! -f "$build" || ! -x "$editor" || ! -s "$root/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" ]]; then
  echo "Unreal 5.9 is missing or incomplete. Connect the SSD and finish the Epic download, or set UE_ROOT." >&2
  exit 2
fi
if ! xcrun metal --version 2>/dev/null; then
  # Xcode's asset service may be unavailable to a restricted build process.
  for tools in /var/run/com.apple.security.cryptexd/mnt/com.apple.MobileAsset.MetalToolchain-*/Metal.xctoolchain/usr/bin; do
    if [[ -x "$tools/metal" && -x "$tools/metallib" ]]; then
      export PATH="$tools:$PATH"
      break
    fi
  done
  metal --version || { echo "Install Metal Toolchain in Xcode Settings > Components." >&2; exit 3; }
fi
if [[ "$mode" == check || "$mode" == ios ]]; then
  if [[ ! -s "$root/Engine/Binaries/IOS/UnrealGame.target" || ! -s "$root/Engine/Binaries/IOS/UnrealGame" ]]; then
    echo "Enable the iOS target in Epic's Unreal Engine 5.9 modules." >&2
    exit 4
  fi
  echo "iOS SDK:"
  xcrun --sdk iphoneos --show-sdk-version
  if [[ "$mode" == check ]]; then exit 0; fi
fi
UE_ROOT="$root" ./Scripts/setup-art.sh
mkdir -p BuildOutput
if [[ "$root" == "$ssd" ]]; then
  # Limit the cache override to this project, leaving global Epic settings alone.
  cache="${ssd%/*}/BreakwaterCache"
else
  cache="$PWD/BuildOutput/DerivedDataCache"
fi
export DOTNET_CLI_HOME="$PWD/BuildOutput/DotNet"
export DOTNET_CLI_TELEMETRY_OPTOUT=1
bash "$build" BreakwaterEditor Mac Development "-Project=$project" -NoHotReloadFromIDE -WaitMutex "-Log=$PWD/BuildOutput/UnrealBuild.log" -NoEngineChanges
run_editor() {
  "$editor" "$project" "-LocalDataCachePath=$cache" "$@"
}
run_editor "-ExecutePythonScript=$PWD/Content/Python/build_material.py" -unattended -nop4 -RenderOffscreen -nosound "-abslog=$PWD/BuildOutput/WharfMaterials.log"
if grep -E "LogPython: Error:|Failed to compile Material .*M_Wharf" BuildOutput/WharfMaterials.log; then
  exit 6
fi
for label in Sash Facade Lacquer MarinePaint Metalwork Steam Plumage Prints Warning Footway RunoffSetts Type Fronds Canopy CoastalSky Seas TouringPaint TouringGlass RunoffLive Shopfront SmokeFilm ApartmentGlass; do
  test -s "Content/Materials/Surfaces/M_Wharf$label.uasset"
done
test -s Content/Materials/Surfaces/T_WharfFigures.uasset
test -s Content/Materials/M_Quay.uasset
test -s Content/Materials/M_Asphalt.uasset
test -s Content/Materials/M_Tide.uasset
test -s Content/Materials/M_Contact.uasset
if [[ "$mode" == build ]]; then
  exit 0
elif [[ "$mode" == ios ]]; then
  # Archive to an empty directory so stale files cannot invalidate the signature.
  output="$(mktemp -d "$PWD/BuildOutput/ios-archive.XXXXXX")"
  bash "$root/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun "-project=$project" -platform=IOS -clientconfig=Development -build -cook -pak -iostore -stage -package -archive "-archivedirectory=$output" -noP4
  UE_ROOT="$root" python3 Tests/VisualPackage.py --wharf --app "$output/Breakwater.app"
  mkdir -p BuildOutput/iOS
  if [[ -d BuildOutput/iOS/Breakwater.app ]]; then
    mv BuildOutput/iOS/Breakwater.app "$output/previous.app"
  fi
  mv "$output/Breakwater.app" BuildOutput/iOS/
  echo "Verified iOS archive at $PWD/BuildOutput/iOS/Breakwater.app"
elif [[ "$mode" == benchmark ]]; then
  marker="$(mktemp "$PWD/BuildOutput/benchmark.XXXXXX")"
  trap 'rm -f "$marker"' EXIT
  run_editor -game -windowed -ResX=1440 -ResY=810 -unattended -nop4 "-HarborBenchmark=$seconds"
  csv="$(find Saved -maxdepth 1 -name 'Harbor-*.csv' -newer "$marker" -print | sort | tail -1)"
  if [[ ! -s "$csv" ]]; then echo "No benchmark CSV produced" >&2; exit 5; fi
  awk -F, -v duration="$seconds" '
    END {
      if ($1 != "replay" || $2+0 < duration) {print "Incomplete replay"; exit 5}
      printf "Mac replay: %.1f s, %.2f fps, p95 %d ms, %d ticks over 50 ms\n", $2, $3, $4, $5
    }' "$csv"
  echo "$PWD/$csv"
elif [[ "$mode" == harbor ]]; then
  run_editor -game -OriginalHarbor -windowed -ResX=1440 -ResY=810 -log
else
  run_editor -game -windowed -ResX=1440 -ResY=810 -log
fi

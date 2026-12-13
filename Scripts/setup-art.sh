#!/bin/bash
# Use only the local Unreal installation's standard template resources.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ! -e Config/DefaultEngine.ini ]]; then
    cp Config/DefaultEngine.ini.example Config/DefaultEngine.ini
fi
root="${UE_ROOT:-/Volumes/SamsungT7Blue/anish/UE_5.9}"
src="$root/Templates/TemplateResources/Standard"
dest=Content/Vehicles/SportsCar
if [[ ! -f "$src/Vehicles/Content/SportsCar/SM_SportsCar.uasset" ||
      ! -f "$src/Building/Content/Textures/T_PolishedConcrete01_BC.uasset" ]]; then
    echo "Unreal template resources missing. Enable Templates and Feature Packs for UE 5.9." >&2
    exit 2
fi
mkdir -p "$dest/Materials/Textures" Content/Building/Textures
copy_asset(){
    if [[ ! -s "$2/${1##*/}" ]]; then cp "$1" "$2/"; fi
}
for file in "$src/Vehicles/Content/SportsCar"/SM_SportsCar*.uasset; do copy_asset "$file" "$dest"; done
for file in "$src/Vehicles/Content/SportsCar/Materials"/*.uasset; do copy_asset "$file" "$dest/Materials"; done
for file in "$src/Vehicles/Content/SportsCar/Materials/Textures"/*.uasset; do copy_asset "$file" "$dest/Materials/Textures"; done
for file in "$src/Building/Content/Textures"/T_{PolishedConcrete01_BC,FineConcrete01_N}.uasset; do copy_asset "$file" Content/Building/Textures; done

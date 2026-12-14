"""Check Breakwater's UE 5.9 iPhone profile overrides without launching the editor.

Run python3 Tests/RetinaTests.py and add --staged after packaging for iOS.
To check a full-screen launch, pass --log DEVICE_LOG --panel WIDTHxHEIGHT
using the display's native pixel dimensions. GPU render targets still
require inspection in a Metal frame capture.
"""
from argparse import ArgumentParser
from collections import defaultdict
import os
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
engine = Path(os.environ.get("UE_ROOT", "/Volumes/SamsungT7Blue/anish/UE_5.9"))
profile = root / "Config/DefaultDeviceProfiles.ini"


def sections(path):
    # Preserve repeated +CVars and the engine's ordered iOS hardware mappings.
    data = defaultdict(list)
    section = ""
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        line = line.strip()
        if line.startswith("["):
            section = line[1:-1]
        elif "=" in line and not line.startswith(";"):
            data[section].append(tuple(line.split("=", 1)))
    return data


parser = ArgumentParser(description=__doc__)
parser.add_argument("--staged", action="store_true")
parser.add_argument("--log", type=Path)
parser.add_argument("--panel", help="native display size in pixels, in either orientation")
args = parser.parse_args()
if bool(args.log) != bool(args.panel):
    parser.error("--log and --panel must be provided together")
base = sections(engine / "Engine/Config/BaseDeviceProfiles.ini")
project = sections(profile)
maps = base["IOSDeviceMappings"] + base["IOSFallbackDeviceMappings"]
targets = {f"iPhone{gen}Pro{suffix}" for gen in (16, 17, 18) for suffix in ("", "Max")}
fragment = "BreakwaterRetina"
uses = {name for name, entries in project.items() if ("+FragmentIncludes", fragment) in entries}
assert uses == {name + " DeviceProfile" for name in targets}, uses
settings = dict(value.split("=", 1) for key, value in project[fragment + " DeviceProfileFragment"]
                if key == "+CVars")
assert settings["r.MobileContentScaleFactor"] == "0" and settings["r.ScreenPercentage"] == "100"

# A directly defined CVar on a leaf wins over a pre-included fragment.
for model in targets:
    section = model + " DeviceProfile"
    assert dict(base[section]).get("DeviceType") == "IOS", model
    assert not any(value.startswith(("r.MobileContentScaleFactor=", "r.Mobile.DesiredRes",
                                     "r.ScreenPercentage=")) for _, value in base[section] + project[section]), model
for identifier, expected in (("iPhone17,1", "iPhone16Pro"), ("iPhone17,2", "iPhone16ProMax"),
                             ("iPhone18,1", "iPhone17Pro"), ("iPhone18,2", "iPhone17ProMax"),
                             ("iPhone19,2", "iPhone18Pro"), ("iPhone19,3", "iPhone18ProMax"),
                             ("iPhone19,7", "iPhone18ProMax"),
                             ("iPhone17,3", "iPhone16"), ("iPhone999,9", "iPhone15")):
    selected = next(name for pattern, name in maps if re.search(pattern, identifier))
    assert selected == expected, (identifier, selected, expected)
print("Passed six native iPhone profiles, hardware mappings and fallback checks.")

if args.staged:
    manifest = root / "Saved/StagedBuilds/IOS/Manifest_UFSFiles_IOS.txt"
    if not manifest.is_file():
        raise SystemExit("No iOS stage manifest yet. Finish the iOS stage before checking it.")
    paths = {line.split("\t", 1)[0].lower() for line in manifest.read_text().splitlines()}
    if "breakwater/config/defaultdeviceprofiles.ini" not in paths or manifest.stat().st_mtime < profile.stat().st_mtime:
        raise SystemExit("The iOS stage lacks the current profiles. Re-stage and package the game.")
    if "engine/content/slate/fonts/roboto-bold.ttf" not in paths:
        raise SystemExit("The iOS stage lacks the bold runtime HUD font.")
    print("The iOS stage manifest includes the device profiles and runtime HUD font.")
    for asset in ("M_Breakers", "T_Bay", "M_Roadbed", "M_Tideway"):
        if f"breakwater/content/materials/surfaces/{asset.lower()}.uasset" not in paths:
            raise SystemExit(f"Missing surface asset in iOS stage: {asset}")
    print("The iOS stage manifest includes the water, shoreline and road assets.")

if args.log:
    if not re.fullmatch(r"[1-9]\d*[xX][1-9]\d*", args.panel):
        parser.error("--panel must have the form WIDTHxHEIGHT")
    panel = sorted(map(int, args.panel.lower().split("x")))
    samples = re.findall(r"Breakwater viewport (\d+)x(\d+) profile=(\S+) contentScale=([\d.-]+) "
                         r"requestedScreenPercentage=([\d.-]+)", args.log.read_text(errors="replace"))
    if not samples:
        raise SystemExit("Missing Breakwater viewport log. Use a development build.")
    width, height, model, scale, percent = samples[-1]
    if model not in targets or float(scale) != 0 or float(percent) != 100:
        raise SystemExit(f"Unexpected device or render settings: {samples[-1]}")
    # FIOSWindow::GetScreenRect rounds each extent up to a multiple of four.
    viewport = sorted((int(width), int(height)))
    if not all(0 <= actual - native <= 3 for actual, native in zip(viewport, panel)):
        raise SystemExit(f"Viewport {width}x{height} does not match panel {args.panel}.")
    print(f"{model}: {width}x{height} viewport matches the panel. Requested scene scale 100%.")
    views = re.findall(r"Breakwater view (\d+)x(\d+) AA=(\S+) primaryLimit=([\d.]+)% secondary=([\d.]+)%",
                       args.log.read_text(errors="replace"))
    if not views:
        raise SystemExit("Missing scene resolution diagnostic.")
    w, h, aa, primary, secondary = views[-1]
    if (width, height) != (w, h) or float(primary) != 100 or float(secondary) != 100:
        raise SystemExit(f"Unexpected scene scaling: {views[-1]}")
    print(f"{aa} with 100% primary limit and 100% secondary scale.")

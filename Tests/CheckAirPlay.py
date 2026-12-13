"""Check the final packaged iOS app or a developer-generated plist.

python3 Tests/CheckAirPlay.py Binaries/IOS/Breakwater.app
Use --log device.log to verify measured engine scaling on a connected TV.
"""
import argparse
from pathlib import Path
import plistlib
import re

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("app", type=Path)
parser.add_argument("--log", type=Path)
parser.add_argument("--require-return", action="store_true",
                    help="Check that each TV session ends with a phone-sized Unreal view.")
args = parser.parse_args()
if args.require_return and not args.log:
    parser.error("--require-return needs --log")
plist = args.app / "Info.plist" if args.app.is_dir() else args.app
info = plistlib.loads(plist.read_bytes())
roles = info["UIApplicationSceneManifest"]["UISceneConfigurations"]
primary = roles["UIWindowSceneSessionRoleApplication"]
external = roles.get("UIWindowSceneSessionRoleExternalDisplayNonInteractive", [])
if not primary or primary[0]["UISceneDelegateClassName"] != "IOSSceneDelegate":
    raise SystemExit("Missing the original Unreal phone scene delegate")
if len(external) != 1 or external[0].get("UISceneDelegateClassName") != "BWExternalScene":
    raise SystemExit("Missing or duplicate TV role. Rebuild the game and regenerate the iOS plist.")
if external[0].get("UISceneConfigurationName") != "Breakwater Display":
    raise SystemExit("Scene registration name differs from the iOS 27 accessory.")
print("Verified separate phone and external scene delegates.")
if args.app.is_dir():
    exe = args.app / info["CFBundleExecutable"]
    binary = exe.read_bytes()
    for token in (b"BWExternalScene", b"registerSceneAccessory:", b"BWPad",
                  b"playHere:", b"Breakwater returning to phone", b"Breakwater TV scene background",
                  b"availableModes", b"UIScreenModeDidChangeNotification", b"Breakwater iOS mode"):
        if token not in binary:
            raise SystemExit(f"{exe} lacks {token.decode()}. Build with the iOS 27 SDK or later.")
    print("Verified controller, scene and accessory names in the app binary.")
if args.log:
    lines = args.log.read_text(errors="replace")
    targets = list(re.finditer(r"Breakwater TV target (\d+)x(\d+)", lines))
    if not targets:
        raise SystemExit("Missing TV transition. Include the app and Unreal logs from a development build.")
    # A route can start at 1080p and switch to UHD before the first
    # frame. Validate the settled target in each connected session.
    for session in re.split(r"Breakwater phone target", lines):
        target = list(re.finditer(r"Breakwater TV target (\d+)x(\d+)", session))
        if not target:
            continue
        w, h = map(int, target[-1].groups())
        section = session[target[-1].end():]
        modes = re.findall(r"Breakwater iOS mode (\d+)x(\d+) max (\d+)x(\d+)", session)
        if modes:
            a,b,m,n = map(int, modes[-1])
            print(f"iOS selected {a}x{b}, largest advertised mode {m}x{n}.")
            if a and b and m and n and a*b < m*n:
                print("A larger mode was offered but was not selected.")
            if a and b and (w+3 < a or h+3 < b):
                raise SystemExit(f"TV target {w}x{h} is below the current iOS mode {a}x{b}.")
        matches = re.findall(r"Breakwater view (\d+)x(\d+) AA=(\S+) primaryLimit=([\d.]+)% secondary=([\d.]+)%", section)
        if not matches:
            raise SystemExit(f"No post-connection view sample found for {w}x{h}.")
        x, y, aa, primary_scale, secondary_scale = matches[-1]
        if not (0 <= int(x)-w < 4 and 0 <= int(y)-h < 4):
            raise SystemExit(f"TV target {w}x{h} and final view {x}x{y} differ.")
        if float(primary_scale) != 100 or float(secondary_scale) != 100:
            raise SystemExit(f"Unexpected render scales {primary_scale}% and {secondary_scale}%.")
        print(f"TV {x}x{y} with {aa}, 100% primary limit and 100% secondary scale.")
    if args.require_return:
        for route in re.split(r"(?=Breakwater TV target )", lines)[1:]:
            # Several TV targets may precede the settled mode. Only check
            # the last one before a phone return or the end of the log.
            if "Breakwater phone target" not in route:
                continue
            samples = re.split(r"Breakwater phone target ", route)[1:]
            size = re.match(r"(\d+)x(\d+)", samples[-1])
            if not size:
                raise SystemExit("Malformed phone return target.")
            w, h = map(int, size.groups())
            views = re.findall(r"Breakwater view (\d+)x(\d+) AA=", samples[-1])
            if not views:
                raise SystemExit("Missing Unreal view after phone return.")
            x, y = map(int, views[-1])
            if not (w and h and 0 <= x-w < 4 and 0 <= y-h < 4):
                raise SystemExit(f"Phone target {w}x{h} and final view {x}x{y} differ.")
            print(f"Phone view restored at {x}x{y}.")
        if lines.rfind("Breakwater phone target") < lines.rfind("Breakwater TV target"):
            raise SystemExit("Log ended on the TV without a phone return.")

"""Check staged iOS assets and optionally validate a single Unreal play session."""
import argparse
import os
import subprocess
from datetime import datetime
from pathlib import Path
import re

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--log', type=Path, help='Editor or device log to check alongside the iOS manifest')
parser.add_argument('--wharf', action='store_true', help='Verify both districts and expect a Wharf runtime log')
parser.add_argument('--app', type=Path, help='Inspect signed, offline application containers in addition to staging')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
manifest = root / 'Saved/StagedBuilds/IOS/Manifest_UFSFiles_IOS.txt'
files = dict(line.split('\t', 1) for line in manifest.read_text().splitlines() if '\t' in line)
materials = ['Surfaces/M_RunoffLive', 'Crowd/T_Groom', 'Surfaces/M_ApartmentGlass', 'Surfaces/M_CoastalSky',
             'Surfaces/T_Marina', 'Surfaces/T_StreetSky', 'Surfaces/T_Bay']
materials.extend(f'Crowd/M_{kind}{i}' for kind in ('Inhabitant', 'Portrait') for i in range(6))
materials += ["Crowd/T_Tailor","Crowd/M_Cornea","Crowd/T_Cornea","Surfaces/M_TouringPaint","Surfaces/M_TouringGlass","Surfaces/M_Seas","Surfaces/M_Fronds","Surfaces/M_CoachTire",
              "Surfaces/M_Linen","Surfaces/M_Portico","Surfaces/M_Brickwork","Surfaces/M_PalmBark",
              "Surfaces/T_Bark015_AO","Surfaces/T_Bricks094_AO","Surfaces/T_PavingStones149_AO","Surfaces/T_CarSky"]
if args.wharf:
    for i in range(6,10):
        materials.append(f"Crowd/M_Inhabitant{i}")
        materials.extend(f"Crowd/T_Walker{i}{suffix}" for suffix in ("","_ORM","_N"))
    for i in range(10):
        key = f"Breakwater/Content/Crowd/Walker{i}.bwc"
        assert key in files, f"Missing character rig {key}"
        stamp = datetime.fromisoformat(files[key].replace("Z", "+00:00"))
        assert abs((root / key.split("/",1)[1]).stat().st_mtime - stamp.timestamp()) < .002, f"Stale rig {key}"
    for suffix in ("CoastalSky", "Seas", "TouringPaint", "TouringGlass", "RunoffLive", "Shopfront",
                   "SmokeFilm", "ApartmentGlass", "Fronds", "Canopy", "Type", "Facade", "Sash", "Lacquer", "MarinePaint", "Metalwork", "Steam", "Plumage", "Prints", "Warning", "Footway", "RunoffSetts"):
        materials.append("Surfaces/M_Wharf" + suffix)
    for suffix in ("Sky", "Marina", "Bay", "CarSky", "StreetSky", "Leaf", "Type", "Weather", "Scuff", "Mirror", "Figures", "Vapour", "Plumage", "Prints"):
        materials.append("Surfaces/T_Wharf" + suffix)
    for key in ("Patina","Tarmac","Belgian","Promenade","SheetMetal"):
        for suffix in ("Color","Roughness","NormalDX"):
            materials.append("Surfaces/T_" + key + "_" + suffix)
    materials.extend(("Surfaces/T_Grit_Color","Surfaces/T_Spall_Color"))
for material in materials:
    path = f'Breakwater/Content/Materials/{material}.uasset'
    assert path in files, f'Missing cooked asset {path}'
for mesh in ('SM_SportsCar', 'SM_SportsCar_Wheel', 'SM_SportsCar_Glass'):
    path = f'Breakwater/Content/Vehicles/SportsCar/{mesh}.uasset'
    assert path in files, f'Missing cooked mesh {path}'
def staged(name):
    rel = f'Content/Lighting/{name}'
    stamp = datetime.fromisoformat(files["Breakwater/" + rel].replace("Z", "+00:00"))
    src = root / rel
    assert abs(src.stat().st_mtime - stamp.timestamp()) < .002, f'Outdated bake {name}'
    return src

layers = ['Island', 'Stems', 'Leaves', 'Blocks', 'Windows', 'Hardware', 'Coast', 'Bays']
if args.wharf:
    layers.extend('Wharf' + layer for layer in ('Solid', 'Hardware', 'Paving', 'Street', 'Panes'))
    credits = staged('WharfTypography.txt').read_text()
    assert 'SIL OPEN FONT LICENSE' in credits and 'Apache License' in credits
for name in layers:
    with staged(name + '.bwl').open('rb') as stream:
        assert stream.read(4) == b'BWL\x02', name
for prefix in (('', 'Wharf') if args.wharf else ('',)):
    staged(prefix + 'Actors.bwp')
    assert staged(prefix + 'Sunset.bws').stat().st_size == 8 + 1536 * 384 * 2
print(f'Verified {len(materials)} packages, {len(layers)} lighting layers, actor probes and sun visibility in iOS staging.')
if args.app:
    app = args.app.resolve()
    subprocess.run(['codesign', '--verify', '--deep', '--strict', str(app)], check=True)
    cooked = app / "cookeddata"
    assert not (cooked / "ue.projectstore").exists(), 'Build depends on local Zen storage'
    packs = cooked / "breakwater/content/paks"
    assert (packs / 'breakwater-ios.ucas').stat().st_size > 0
    assert (packs / 'global.utoc').stat().st_size > 0
    engine = Path(os.environ.get('UE_ROOT', '/Volumes/SamsungT7Blue/anish/UE_5.9'))
    def inventory(ext):
        run = subprocess.run([str(engine / 'Engine/Binaries/Mac/UnrealPak'),
            str(packs / ('breakwater-ios.'+ext)), '-List', '-unattended'], check=True, text=True,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        return set(re.findall(r'"(?:\.\./)*(Breakwater/[^"]+)" offset:', run.stdout))
    payload = inventory('utoc') | inventory('pak')
    for path in files:
        if path.startswith('Breakwater/Content/') and path.endswith(('.uasset','.bwl','.bwp','.bws','.bwc','WharfTypography.txt')):
            assert path in payload, f'Manifest entry absent from archive {path}'
    print(f'Verified signature and {len(payload)} game files inside {app.name}.')
if args.log:
    log = args.log.read_text(errors='replace')
    # A successful cook can still yield a simplified body with no separable windows.
    assert 'Breakwater coupe glazing unavailable' not in log, 'Coupe fell back to the opaque body'
    expected = (('Breakwater district Wharf', 'Breakwater Wharf illumination 5/5 layers',
                 'road=M_WharfRunoffLive glass=M_WharfShopfront water=M_WharfSeas')
                if args.wharf else ('Breakwater illumination 8/8 layers', 'Breakwater surfaces water=M_Seas road=M_RunoffLive'))
    assert 'Breakwater lighting needs rebuild' not in log, 'Lighting mismatch'
    for token in (*expected, 'Breakwater loaded 193563 light probes', 'Breakwater solar visibility loaded', 'Breakwater high detail people 1',
                  'Breakwater coupe glazing 324 triangles, cockpit installed'):
        assert token in log, f'Play session missing {token}'
    cast = re.findall(r'Breakwater loaded (\d+)/(\d+) people, .*?CPU meshes 1/1', log)
    assert cast and all(a == b and int(a) > 0 for a,b in cast), 'Incomplete cast or unreadable vehicle mesh'
    print(f'Verified runtime lighting, surfaces, cast and cockpit in {args.log.name}.')

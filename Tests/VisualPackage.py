"""Check staged iOS assets and optionally validate a single Unreal play session."""
import argparse
from datetime import datetime
from pathlib import Path
import re

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--log', type=Path, help='Editor or device log to check alongside the iOS manifest')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
manifest = root / 'Saved/StagedBuilds/IOS/Manifest_UFSFiles_IOS.txt'
files = dict(line.split('\t', 1) for line in manifest.read_text().splitlines() if '\t' in line)
materials = ['Surfaces/M_RunoffLive', 'Crowd/T_Groom', 'Surfaces/M_ApartmentGlass', 'Surfaces/M_CoastalSky',
             'Surfaces/T_Marina', 'Surfaces/T_StreetSky', 'Surfaces/T_Bay']
materials.extend(f'Crowd/M_{kind}{i}' for kind in ('Inhabitant', 'Portrait') for i in range(6))
materials += ["Crowd/M_Cornea","Crowd/T_Cornea","Surfaces/M_TouringPaint","Surfaces/M_TouringGlass","Surfaces/M_Seas","Surfaces/M_Fronds","Surfaces/M_CoachTire",
              "Surfaces/M_Linen","Surfaces/M_Portico","Surfaces/M_Brickwork","Surfaces/M_PalmBark",
              "Surfaces/T_Bark015_AO","Surfaces/T_Bricks094_AO","Surfaces/T_PavingStones149_AO","Surfaces/T_CarSky"]
for material in materials:
    path = f'Breakwater/Content/Materials/{material}.uasset'
    assert path in files, f'Missing cooked asset {path}'
for mesh in ('SM_SportsCar', 'SM_SportsCar_Wheel', 'SM_SportsCar_Glass'):
    path = f'Breakwater/Content/Vehicles/SportsCar/{mesh}.uasset'
    assert path in files, f'Missing cooked mesh {path}'
for name in ('Island', 'Stems', 'Leaves', 'Blocks', 'Windows', 'Hardware', 'Coast', 'Bays'):
    rel = f'Content/Lighting/{name}.bwl'
    src = root / rel
    timestamp = datetime.fromisoformat(files['Breakwater/'+rel].replace('Z', '+00:00'))
    assert abs(src.stat().st_mtime - timestamp.timestamp()) < .002, f'Outdated bake {name}'
    with src.open('rb') as stream:
        assert stream.read(4) == b'BWL\x02', name
rel = "Content/Lighting/Actors.bwp"
stamp = datetime.fromisoformat(files["Breakwater/" + rel].replace("Z", "+00:00"))
assert abs((root / rel).stat().st_mtime - stamp.timestamp()) < .002
solar = "Content/Lighting/Sunset.bws"
stamp = datetime.fromisoformat(files["Breakwater/" + solar].replace("Z", "+00:00"))
assert abs((root / solar).stat().st_mtime - stamp.timestamp()) < .002
assert (root / solar).stat().st_size == 8 + 1536 * 384 * 2
print("Verified actor lighting probe field and sun visibility.")
print(f'Verified {len(materials)} material and texture packages and all eight current lighting layers on iOS.')
if args.log:
    log = args.log.read_text(errors='replace')
    # A successful cook can still yield a simplified body with no separable windows.
    assert 'Breakwater coupe glazing unavailable' not in log, 'Coupe fell back to the opaque body'
    for token in ('Breakwater loaded 193563 light probes', 'Breakwater illumination 8/8 layers',
                  'Breakwater surfaces water=M_Seas road=M_RunoffLive', 'Breakwater solar visibility loaded', 'Breakwater high detail people 1',
                  'Breakwater coupe glazing 324 triangles, cockpit installed'):
        assert token in log, f'Play session missing {token}'
    cast = re.findall(r'Breakwater loaded (\d+)/(\d+) people, .*?CPU meshes 1/1', log)
    assert cast and all(a == b and int(a) > 0 for a,b in cast), 'Incomplete cast or unreadable vehicle mesh'
    print(f'Verified runtime lighting, surfaces, cast and cockpit in {args.log.name}.')

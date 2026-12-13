"""Check that the staged iOS game includes the new material graphs and current lighting."""
from datetime import datetime
from pathlib import Path

root = Path(__file__).resolve().parents[1]
manifest = root / 'Saved/StagedBuilds/IOS/Manifest_UFSFiles_IOS.txt'
files = dict(line.split('\t', 1) for line in manifest.read_text().splitlines() if '\t' in line)
materials = ['Crowd/T_Groom', 'Surfaces/M_ApartmentGlass', 'Surfaces/M_CoastalSky',
             'Surfaces/T_Marina', 'Surfaces/T_StreetSky', 'Surfaces/T_Bay']
materials.extend(f'Crowd/M_{kind}{i}' for kind in ('Inhabitant', 'Principal') for i in range(6))
materials += ["Crowd/M_Ocular","Crowd/T_Cornea","Surfaces/M_CoachPaint","Surfaces/M_CoachTire",
              "Surfaces/M_Linen","Surfaces/M_Portico","Surfaces/M_Brickwork","Surfaces/M_PalmBark",
              "Surfaces/T_Bark015_AO","Surfaces/T_Bricks094_AO","Surfaces/T_PavingStones149_AO","Surfaces/T_CarSky"]
for material in materials:
    path = f'Breakwater/Content/Materials/{material}.uasset'
    assert path in files, f'Missing cooked asset {path}'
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
print("Verified actor lighting probe field.")
print(f'Verified {len(materials)} material and texture packages and all eight current lighting layers on iOS.')

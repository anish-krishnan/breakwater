"""Check that the staged iOS game includes the new material graphs and current lighting."""
from datetime import datetime
from pathlib import Path

root = Path(__file__).resolve().parents[1]
manifest = root / 'Saved/StagedBuilds/IOS/Manifest_UFSFiles_IOS.txt'
files = dict(line.split('\t', 1) for line in manifest.read_text().splitlines() if '\t' in line)
materials = ['Crowd/T_Groom', 'Surfaces/M_ApartmentGlass', 'Surfaces/M_CoastalSky',
             'Surfaces/T_Marina', 'Surfaces/T_StreetSky', 'Surfaces/T_Bay']
materials.extend(f'Crowd/M_{kind}{i}' for kind in ('Resident', 'Closeup') for i in range(6))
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
print(f'Verified {len(materials)} material and texture packages and all eight current lighting layers on iOS.')

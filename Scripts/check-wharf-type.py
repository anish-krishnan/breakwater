"""Offline integrity check for the project-local fonts and staged notices."""
from pathlib import Path
from hashlib import sha256
from urllib.parse import unquote
import csv
import argparse
import sys

root = Path(__file__).resolve().parents[1]
folder = root / 'Build/Type'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--credits', action='store_true', help='regenerate notices after a deliberate source change')
args = parser.parse_args()
with (folder / 'Sources.tsv').open() as source:
    rows = list(csv.DictReader(source, delimiter='\t'))
files = {}
for row in rows:
    name = row['file']
    if name in files or Path(name).name != name:
        sys.exit(f'Unexpected or duplicate file {name}')
    file = folder / name
    if sha256(file.read_bytes()).hexdigest() != row['sha256']:
        sys.exit(f'Font source or license differs from manifest in {file}')
    files[name] = row['source']
faces = [name for name in files if name.endswith('.ttf')]
if len(faces) != 16 or len(rows) != 2 * len(faces):
    sys.exit('Expected a font and license for each of the 16 cuts')
text = 'Breakwater typography credits and licenses\nGlyphs rendered using the following unmodified fonts.\n'
for filename in faces:
    license_name = Path(filename).stem + '.txt'
    if license_name not in files:
        sys.exit(f'No license listed for {filename}')
    url = files[filename]
    text += '\n' + unquote(url.split('/')[-1]) + '\n' + url + '\n'
    text += (folder / license_name).read_text() + '\n'
target = root / 'Content/Lighting/WharfTypography.txt'
if args.credits:
    target.write_text(text)
elif target.read_text() != text:
    sys.exit('Stale WharfTypography.txt. Run Scripts/check-wharf-type.py --credits after reviewing licenses.')
print(f'Checked {len(faces)} font sources with matching notices')

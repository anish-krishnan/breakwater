#!/usr/bin/env python3
"""Audit Jefferson's curb transitions from local USGS 2023 3DEP nodes.

Run python3 Scripts/wharf-curbs.py DIRECTORY --csv observations.csv
with NumPy, laspy[lazrs] and pyproj. Use CA_SanFrancisco_1_B23/ept-data/
8-X-Y-125.laz nodes, X 132 to 138 and Y 195 to 199. No network access.
A break in class 2 elevations is a candidate curb edge. Crosswalks,
driveways and merged returns make some segments ambiguous.
"""
import argparse
import csv
import runpy
from pathlib import Path

import laspy
import numpy as np

coordinates = runpy.run_path(str(Path(__file__).with_name("wharf-helm.py")))["coordinates"]


def ground(directory):
    parts = []
    for name in sorted(directory.glob("8-*-*-125.laz")):
        data = laspy.read(name)
        x, y, height = coordinates(data)
        selected = ((np.asarray(data.classification) == 2) &
                    (np.abs(x) < 140) & (np.abs(y) < 10))
        if selected.any():
            parts.append(np.stack([v[selected] for v in (x, y, height)]))
    if not parts:
        raise ValueError("No Jefferson Street ground samples in the specified nodes")
    return np.concatenate(parts, axis=1)


def estimate(distance, z):
    candidates = []
    for n in range(25, 87):
        edge = n * .1
        inner = z[(distance > edge - .38) & (distance <= edge)]
        outer = z[(distance > edge) & (distance <= edge + .38)]
        if min(len(inner), len(outer)) >= 6:
            step = np.median(outer) - np.median(inner)
            candidates.append((step, edge, len(inner), len(outer)))
    return max(candidates) if candidates else (None, None, 0, 0)


def rows(x, y, z):
    for start in range(-140, 140, 10):
        ix = (x >= start) & (x < start+10)
        for face, sign in [('North', -1), ('South', 1)]:
            step, edge, inner, outer = estimate(y[ix]*sign, z[ix])
            location = edge*sign if edge is not None else None
            station = start + 5
            # Keep these annotations in sync with WharfRoutes.inl.
            west = max(0, min(1, (-station-48)/40))
            east = max(0, min(1, (station+12)/28))
            model = -5.2-2.86*west-1.68*east if sign == -1 else (4.75 if station < 0 else 3.3)
            if step is None:
                label = 'Sparse'
            elif abs(station) < 10 or not .08 <= step <= .24:
                label = 'Ambiguous'
            else:
                label = 'Candidate'
            residual = model-location if location is not None else None
            def fmt(a):
                return '' if a is None else f'{a:.3f}'
            yield (start, start+10, face, fmt(location), fmt(model), fmt(residual),
                   fmt(step), inner, outer, label)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--csv', type=Path, required=True)
    args = parser.parse_args()
    result = list(rows(*ground(args.directory)))
    with args.csv.open('w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['From X m', 'To X m', 'Curb', '2023 break Y m', 'Model midpoint Y m',
                         'Model minus break m', 'Median rise m', 'Road points', 'Outside points', 'Interpretation'])
        writer.writerows(result)
    for side in ('North', 'South'):
        values = [abs(float(r[5])) for r in result if r[2] == side and r[-1] == 'Candidate']
        if values:
            print(side, len(values), 'candidates. Median absolute offset %.2f m. Max %.2f m.' %
                  (np.median(values), max(values)))

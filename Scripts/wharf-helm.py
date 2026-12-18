#!/usr/bin/env python3
"""Recover the Taylor/Jefferson crab wheel in Breakwater's local metre frame.

Use the original USGS 3DEP public EPT node from the 2023 survey
https://s3-us-west-2.amazonaws.com/usgs-lidar-public/CA_SanFrancisco_1_B23/ept-data/8-135-198-125.laz

Run with Python, NumPy, laspy[lazrs], and pyproj.
    python3 Scripts/wharf-helm.py /path/to/8-135-198-125.laz

Offline diagnostic only. No bundled lidar, gameplay dependency or downloads.
Airborne returns oversample upward surfaces. The inferred axle and rim are
estimates, not a ground survey. The handgrips and support details are art.
"""
import argparse
from math import atan2, cos, pi, radians, sin, sqrt

import laspy
import numpy as np
import pyproj


def coordinates(cloud):
    # Identical origin, spheroid and street rotation to wharf-map.py.
    lon, lat, angle = -122.415802425, 37.808214054, 0.157961384
    phi = radians(lat)
    k = 1 - 0.00669438 * sin(phi) ** 2
    sx = pi / 180 * 6378137 * cos(phi) / sqrt(k)
    sy = pi / 180 * 6378137 * (1 - 0.00669438) / k**1.5
    lng, lt = pyproj.Transformer.from_crs(3857, 4326, always_xy=True).transform(
        np.asarray(cloud.x), np.asarray(cloud.y)
    )
    east, south = (lng - lon) * sx, (lat - lt) * sy
    c, s = cos(angle), sin(angle)
    return east * c - south * s, south * c + east * s, np.asarray(cloud.z)


def measure(cloud):
    x, y, z = coordinates(cloud)
    plaza = (x > 6.4) & (x < 12.4) & (y > -14) & (y < -7.7)
    if not np.any(plaza):
        raise ValueError("Missing plaza samples. Supply the specified USGS node.")
    # The surrounding paving is in the 3–4 m NAVD88 band. Removing the
    # lower 1.5 m also discards people and street furniture.
    base = np.median(z[plaza & (z < 3.98)])
    sample = plaza & (z > base + 1.5)
    pts = np.stack((x[sample], y[sample], z[sample] - base), axis=1)
    upper = pts[pts[:, 2] > 9]
    center = upper[:, :2].mean(axis=0)
    # Project the smallest-variance normal of the two-sided sign onto
    # the ground. Both plane-normal signs describe the same facing.
    disk = pts[(pts[:, 2] > 4) & (pts[:, 2] < 8.4)]
    axes = np.linalg.svd(disk - disk.mean(axis=0), full_matrices=False)[2]
    normal = axes[-1, :2]
    normal *= np.sign(normal[1]) / np.linalg.norm(normal)
    tangent = np.array((normal[1], -normal[0]))
    yaw = atan2(tangent[1], tangent[0])
    # Ring fit on the laser returns away from the centre of the shaft.
    # Seek the strongest annular cluster with a 10 cm Gaussian bandwidth
    # below the post tops. Isolated tips do not constrain the rim radius.
    u = (pts[:, :2] - center) @ tangent
    d = (pts[:, :2] - center) @ normal
    band = (pts[:, 2] > 3.7) & (pts[:, 2] < 8.77) & (np.abs(d) > .15)
    radii = np.arange(1.96, 2.49, .01)
    best = (0, 0, 0)
    for h in np.arange(5.86, 6.75, .01):
        distances = np.hypot(u[band], pts[band, 2] - h)
        support = np.exp(-((distances[:, None] - radii) / .10)**2).sum(axis=0)
        i = np.argmax(support)
        best = max(best, (support[i], h, radii[i]))
    print(f"{len(pts)} elevated points, {len(upper)} post tops, local pavement {base:.2f} m NAVD88")
    print(f"center=({center[0]:.2f},{center[1]:.2f}) yaw={yaw:.3f} rad")
    print(f"axle={best[1]:.2f} rim={best[2]:.2f} top={upper[:, 2].max():.2f} m above paving")
    for low, high in [(-.70, -.28), (-.28, .22), (.22, .70)]:
        pole = pts[(pts[:, 2] > 9) & (u >= low) & (u < high)]
        print(f"post [{low:.2f},{high:.2f}) m: max z {pole[:, 2].max():.2f} m ({len(pole)} samples)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("node", help="Path to 8-135-198-125.laz")
    measure(laspy.read(parser.parse_args().node))

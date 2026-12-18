#!/usr/bin/env python3
"""Rebuild only the four additional Wharf residents, indices 6 through 9.

python3 Scripts/wharf-cast.py path/to/GLBs [--fetch] [--check]

Mint, CC0 1.0, retrieved 2026-12-17. Source pages are
https://mint.gg/free-3d-models/<slug> . Retain the hash checks: garment
boundaries, isolated limbs and the measured landmarks are mesh-specific.
"""
import argparse
import hashlib
from pathlib import Path
import runpy
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]
base = runpy.run_path(str(ROOT / "Scripts/fit-crowd.py"))
extract = runpy.run_path(str(ROOT / "Scripts/extract-crowd.py"))["images"]
smooth, curve = base["smooth"], base["curve"]
# Published GLB locations and SHA-256 of downloaded bytes, in cast order.
MODELS = (
    ("middle-aged-man", "00be687f127edfade8b940cac25648439695131aeeffa905139a8e3e49d5739d",
     "15dabe5726d2a44f91f85c8f759bedc01a3130548470e0bab95ce6a217f3125b"),
    ("realistic-young-black-woman", "e3a8386f46cb84bb27adab28ce66e482caf567cd03018992d8cc393978854574",
     "8a565f7e2fb00a243cece1fe969ce7125d5bb10cbafbe08ef3488c048579b7e2"),
    ("realistic-bald-man", "22e0b6c3906c01823008d36efe6b4494a7aa80245e8aeba6a6ec57c7224a52d8",
     "7f676dad4ae3ad7977c0abc618577f9ecc709f4e05b0b3cf98e63f6b27ba8296"),
    ("gray-haired-woman", "3d5e86c9342958e49c926a066b4cc5592021420d63c704acf23964939cc07369",
     "c498bb221362b032ca800f3856089fdd581d0a0823857504be2bfa6d9e197c27"),
)
# Source millimetres above the sole. Sagittal centres at calf, knee,
# pelvis, shoulder. Left/right calf and knee centres. Horizontal scale.
TORSO = (
    (-75,-38,-20,-49,139,139,129,129,.84),
    (-18,8,-14,-44,126,126,124,124,.83),
    (-77,-39,-21,-43,137,137,123,123,.86),
    (-73,-46,-35,-39,134,141,124,121,.80),
)
# Below the armpit, resolve hand vs trouser using actual welded topology.
# Each row gives height, fore-aft centre and transverse centre of the arm.
SLEEVES = (
    ((800,19,293),(940,21,294),(1020,-7,306),(1120,-36,290),(1240,-64,264),(1450,-68,213)),
    ((740,37,260),(890,41,264),(980,7,255),(1120,-40,226),(1240,-63,208),(1450,-65,188)),
    ((790,24,351),(940,24,343),(1020,-3,343),(1120,-36,314),(1240,-67,283),(1450,-61,211)),
)
LIMITS = (1260,1240,1300)


def arm_vertices(index, points, graph):
    if index == 3:  # Clasped hands. Preserve the full pose at the torso.
        return set()
    arms = set()
    for sign in (-1, 1):
        seed = max((i for i, p in enumerate(points) if 880 < p[2] < 990),
                   key=lambda i: points[i][1]*sign)
        group = {seed}
        queue = [seed]
        for i in queue:
            for j in graph[i]:
                if j not in group and points[j][2] < LIMITS[index]:
                    queue.append(j)
                    group.add(j)
        if not 600 < len(group) < 1100 or min(points[j][2] for j in group) < 715:
            raise ValueError("Sleeve unexpectedly joined the body")
        arms.update(group)
    return arms


def fit(index, points, graph):
    calf, knee, hip, shoulder, la, ra, lk, rk, scale = TORSO[index]
    crown = max(q[2] for q in points)
    ankle = [base["shoe_axis"](points, sign) for sign in (-1, 1)]
    heights = [(0,0),(87,77),(545,491),(950,910),(1490,1424),(crown,1810)]
    arms = arm_vertices(index, points, graph)
    if arms:
        pitch = [(z,x) for z,x,y in SLEEVES[index]]
        width = [(z,y) for z,x,y in SLEEVES[index]]
    out, weights = [], []
    for j,(x,y,z) in enumerate(points):
        h = curve(z,heights)
        centre = curve(z,[(0,calf),(300,calf),(545,knee),(950,hip),(1490,shoulder),(crown,shoulder)])
        right = int(y > 0)
        heel,toe,rear,front = ankle[right]
        boot = 1.-smooth(107,251,z)
        along = (x-heel)/(toe-heel)
        forward = (x-centre)*scale
        forward += boot*(-76+244*along-forward)
        axis = curve(z,[(0,(la,ra)[right]),(300,(la,ra)[right]),(545,(lk,rk)[right]),(950,95)])
        axis += boot*(rear+(front-rear)*along-axis)
        shift = (1.-smooth(595,872,z))*smooth(0,53,abs(y))
        side = abs(y)*scale+shift*(91-axis*scale)
        arm = 0.
        if arms:
            # Blend into the shoulder via the sleeve above the cut plane.
            limit = LIMITS[index]
            fade = smooth(limit-94,limit,z)
            edge = curve(z,[(0,171),(1310,166),(1510,154)])
            upper = smooth(edge-23,edge+36,abs(y))*(1.-smooth(1390,1550,z))
            if index == 1:
                upper *= smooth(-158,-120,x)  # Hair over the shoulder
            arm = (1.-fade)*float(j in arms) + fade*upper
            rest = curve(h,[(0,199),(910,204),(1117,206),(1424,188)])
            side += arm*(rest-curve(z,width)*scale-shift*(91-axis*scale))
            forward += arm*(14.-(curve(z,pitch)-centre)*scale)
        out.append((forward*.001,side*(1 if right else -1)*.001,h*.001))
        chest = smooth(928,1105,h)
        thigh = 1.-smooth(765,956,h)
        lower = 1.-smooth(418,565,h)
        shoe = 1.-smooth(79,158,h)
        elbow = 1.-smooth(1054,1187,h)
        seam = 13+47*smooth(657,898,h)
        split = smooth(-seam,seam,y)
        w = [0.]*12
        w[0] = (1-arm)*(1-thigh)*(1-chest)
        w[11] = (1-arm)*(1-thigh)*chest
        w[3+right] = arm*(1-elbow)
        w[7+right] = arm*elbow
        for i,fraction in enumerate((1-split,split)):
            lead = (1-arm)*thigh*fraction
            w[1+i] = lead*(1-lower)
            w[5+i] = lead*lower*(1-shoe)
            w[9+i] = lead*lower*shoe
        weights.append(w)
    return out,base["relax"](graph,weights)


def convert(index, path):
    src,norm,uv,indices = base["unpack"](path)
    # Weld across UV islands for deformation and area-weighted normals.
    ids = {}
    links = [ids.setdefault(p,len(ids)) for p in src]
    floor = min(p[1] for p in ids)
    points = [(z*1000,-x*1000,(y-floor)*1000) for x,y,z in ids]
    welded = [links[j] for j in indices]
    points,weights = fit(index,points,base["neighbours"](points,welded))
    normals = base["normals"](points,welded)
    data = bytearray(struct.pack("<II",len(links),len(indices)))
    for j,i in enumerate(links):
        x,y,z = norm[j]
        w = weights[i]
        bones = sorted(range(12),key=w.__getitem__,reverse=True)[:4]
        total = sum(w[b] for b in bones)
        data.extend(base["VERTEX"].pack(*points[i],*(normals[i] or (z,-x,y)),
                                        *uv[j],*bones,*(w[b]/total for b in bones)))
    data.extend(struct.pack(f"<{len(indices)}I",*indices))
    return data


def source(directory, model, fetch):
    slug, key, digest = model
    target = directory / (slug+".glb")
    if fetch and not target.exists():
        content = subprocess.check_output([
            "curl", "--fail", "--location", "--silent", "--show-error", "--proto", "=https",
            "--max-time", "30", "--max-filesize", "4194304", "https://cdn.mint.gg/owned-artifacts/"+key])
        if hashlib.sha256(content).hexdigest() != digest:
            raise ValueError("Downloaded GLB mismatch for " + slug)
        target.parent.mkdir(parents=True,exist_ok=True)
        target.write_bytes(content)
    if hashlib.sha256(target.read_bytes()).hexdigest() != digest:
        raise ValueError("Expected the original CC0 GLB for " + slug)
    return target


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path,help="Input GLB directory")
    parser.add_argument("--fetch",action="store_true",help="Download missing original GLBs from Mint")
    parser.add_argument("--check",action="store_true",help="Verify existing results without replacing them")
    parser.add_argument("--output",type=Path,default=ROOT,help="Alternative project root for test generation")
    args = parser.parse_args()
    output = {}
    for index,model in enumerate(MODELS):
        glb = source(args.directory.expanduser(),model,args.fetch)
        output[f"Content/Crowd/Walker{6+index}.bwc"] = convert(index,glb)
        for suffix,data in extract(glb):
            output[f"Build/Crowd/T_Walker{6+index}{suffix}.jpg"] = data
    for relative,data in output.items():
        path = args.output/relative
        if not path.exists() or path.read_bytes()!=data:
            if args.check:
                raise ValueError("Stale or missing " + relative)
            path.parent.mkdir(parents=True,exist_ok=True)
            path.write_bytes(data)
        print(f"{hashlib.sha256(data).hexdigest()} {len(data):9d} {relative}")


if __name__ == "__main__":
    main()

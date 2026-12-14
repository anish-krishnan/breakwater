#!/usr/bin/env python3
"""Generate CaptureCycles.h with Python 3 and three local CMU BVH takes.

Run python3 Scripts/retarget-walk.py /path/to/bvh from project root.
Input files from https://github.com/una-dinosauria/cmu-mocap/tree/master/data
(subdirectories 002 and 007). Bruce Hahne's 2010 BVH conversion places no
additional restrictions. CMU permits inclusion in commercial products, but
prohibits resale of motion data itself, including in converted form.
See https://mocap.cs.cmu.edu/ for terms.
"""
from hashlib import sha1
from math import acos, atan2, cos, degrees, hypot, radians, sin
from pathlib import Path
import sys


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def multiply(a, b):
    return [[dot(row, column) for column in zip(*b)] for row in a]


def rotation(angles):
    z, y, x = map(radians, angles)
    rz = [[cos(z), -sin(z), 0], [sin(z), cos(z), 0], [0, 0, 1]]
    ry = [[cos(y), 0, sin(y)], [0, 1, 0], [-sin(y), 0, cos(y)]]
    rx = [[1, 0, 0], [0, cos(x), -sin(x)], [0, sin(x), cos(x)]]
    return multiply(multiply(rz, ry), rx)


def read(path, git_id):
    data = path.read_bytes()
    blob = b'blob %d\0' % len(data) + data
    if sha1(blob).hexdigest() != git_id:
        raise ValueError(f'Unexpected input revision or line endings in {path}')
    hierarchy, motion = data.decode().split('MOTION')
    stack, skeleton = [], []
    for line in hierarchy.splitlines():
        parts = line.split()
        if parts[0] in ('ROOT', 'JOINT', 'End'):
            stack.append(parts[1])
        if parts[0] == '}':
            stack.pop()
        if parts[0] == 'OFFSET' and stack[-1] != 'Site':
            skeleton.append((stack[-1], stack[-2] if len(stack) > 1 else None,
                             tuple(map(float, parts[1:]))))
    frames = []
    for line in motion.strip().splitlines()[2:]:
        values = list(map(float, line.split()))
        pos, basis = {}, {}
        for i, (joint, parent, offset) in enumerate(skeleton):
            r = rotation(values[3+3*i:6+3*i])
            basis[joint] = multiply(basis[parent], r) if parent else r
            pos[joint] = [v + dot(row, offset) for v, row in
                          zip(pos[parent], basis[parent])] if parent else values[:3]
        frames.append(pos)
    return frames


def channels(p, heading):
    # BVH uses +X left and +Z forward. Resolve each upper arm relative
    # to the instantaneous shoulder line to remove torso rotation.
    def vector(end, start, yaw=heading):
        x, y, z = [a - b for a, b in zip(p[end], p[start])]
        return z*cos(yaw) + x*sin(yaw), z*sin(yaw) - x*cos(yaw), y

    x, y, z = vector('RightArm', 'LeftArm')
    turn = atan2(-x, y)
    roll = atan2(-z, hypot(x, y))
    result = [degrees(turn), degrees(roll)]
    for side in ('Left', 'Right'):
        upper = vector(side+'ForeArm', side+'Arm', heading-turn)
        lower = vector(side+'Hand', side+'ForeArm', heading-turn)
        result += [degrees(atan2(upper[0], -upper[2])),
                   degrees(acos(max(-1, min(1, dot(upper, lower)/(hypot(*upper)*hypot(*lower))))))]
    # The head stays independent so street glances and player aiming
    # can counter-rotate against the captured forward lean.
    x, y, z = vector('Neck', 'Hips')
    result.append(degrees(atan2(-x, z)))
    # Retarget lengths by the measured femur + tibia, not the BVH unit
    # convention. Output centimetres on our 41.9 + 41.4 cm leg.
    scale = 83.3 / (hypot(*vector('LeftLeg', 'LeftUpLeg')) +
                    hypot(*vector('LeftFoot', 'LeftLeg')))
    x, y, z = vector('RightUpLeg', 'LeftUpLeg')
    result.extend((degrees(atan2(-x, y)), degrees(atan2(-z, hypot(x, y)))))
    x, y, z = p['Hips']
    result.extend((scale*(z*sin(heading)-x*cos(heading)), scale*y))
    x, _, z = vector('Head', 'Neck')
    result.append(degrees(atan2(-x, z)))
    for side in ('Left', 'Right'):
        result.append(scale*p[side+'Foot'][1])
    for side in ('Left', 'Right'):
        x, y, z = vector(side+'ForeArm', side+'Arm', heading-turn)
        result.append(degrees(atan2(-y, hypot(x, z))))
    return result


# Consecutive left ankle forward extrema (frame zero is the bind pose).
TAKES = [
    ('02_01', '5c5661c84c581711d3daa69d87c25b6a92ec4342', 134, 265),
    ('07_01', '0e50b7db19c7ea0bf2cd3df942f82642b9b22ebc', 55, 186),
    ('02_03', 'b1827c0d03ebf474e518413aca7af300a3e65625', 48, 140),
]


def cycle(path, git_id, start, end):
    frames = read(path, git_id)
    dx, _, dz = [a - b for a, b in zip(frames[-1]['Hips'], frames[1]['Hips'])]
    samples = [channels(frame, atan2(dx, dz)) for frame in frames]
    # Crossfade consecutive steps in a 12-frame window around heel strike.
    # Keep the subject's asymmetry, removing the mean of each channel to
    # let the fitted rig supply its own relaxed angles and fabric clearance.
    period = end - start
    rows = []
    for i in range(24):
        offset = round(i*period/24)
        offset = offset-period if offset >= period-6 else offset
        row = samples[start+offset]
        if abs(offset) < 6:
            f = (6-offset)/12
            row = [a + (b-a)*f for a, b in zip(row, samples[end+offset])]
        rows.append(row)
    means = [sum(column)/len(rows) for column in zip(*rows)]
    return [[round(100*(v-m)) for v, m in zip(row, means)] for row in rows]


if __name__ == '__main__':
    lines = ['#pragma once', '// Generated by Scripts/retarget-walk.py. Hundredths of degrees or centimetres.',
             '// The data used in this project was obtained from mocap.cs.cmu.edu.',
             '// The database was created with funding from NSF EIA-0196217.',
             '// BVH conversion by Bruce Hahne. Do not resell these data separately.',
             'namespace bw::capture {',
             'enum Channel { ChestYaw, ChestRoll, LeftArm, LeftElbow, RightArm, RightElbow,',
             '    TrunkPitch, HipYaw, HipRoll, SwayCm, RiseCm, HeadPitch, LeftLiftCm, RightLiftCm,',
             '    LeftArmRoll, RightArmRoll, ChannelCount };',
             'inline constexpr short keys[3][24][ChannelCount]={']
    for name, revision, first, last in TAKES:
        lines.append('    { // CMU ' + name)
        for row in cycle(Path(sys.argv[1])/(name+'.bvh'), revision, first, last):
            if len(row) != 16 or any(abs(v) > 32767 for v in row):
                raise ValueError(f'Invalid key in {name}')
            lines.append('        {' + ','.join(f'{v:5}' for v in row) + '},')
        lines.append('    },')
    lines.extend(['};', '}', ''])
    Path('Source/Breakwater/CaptureCycles.h').write_text('\n'.join(lines))

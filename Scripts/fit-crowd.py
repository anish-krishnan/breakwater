#!/usr/bin/env python3
"""Fit six unrigged GLB scans to the Breakwater gait skeleton, in metres.

Run python3 Scripts/fit-crowd.py [folder containing realistic-young-*.glb].
The source meshes are single-primitive glTFs. UV seams keep their own vertices
but share deformation weights, including across material and tangent splits.
"""
import json
import math
from pathlib import Path
import struct
import sys

NAMES = ('asian-woman', 'black-man', 'indian-man', 'latina-woman',
         'man-in-hoodie', 'woman-in-hoodie')
DEST = Path(__file__).resolve().parents[1] / 'Content' / 'Crowd'
VERTEX = struct.Struct('<8f4B4f')
assert VERTEX.size == 52

# Source landmarks measured on horizontal cross sections, in millimetres.
# Left/right calf centre, left/right knee centre, sagittal calf and knee
# centres, hip centre, shoulder centre, knee/hip/shoulder crown heights.
LANDMARKS = (
    (61,61,74,74,-57,-42,-24,-14,544,963,1480),
    (143,129,130,115,-64,-16,0,-25,550,936,1486),
    (120,117,115,110,-79,-38,-32,-45,553,941,1481),
    (92,142,97,128,-45,-12,4,3,555,957,1489),
    (128,128,122,122,-43,4,17,-16,544,935,1476),
    (141,152,124,127,-23,5,29,1,546,936,1481),
)


def unpack(path):
    with path.open('rb') as src:
        magic, version, size, length, kind = struct.unpack('<4sIII4s', src.read(20))
        if (magic, version, kind) != (b'glTF', 2, b'JSON') or size != path.stat().st_size:
            raise ValueError(f'Not a GLB 2 file: {path}')
        doc = json.loads(src.read(length))
        length, kind = struct.unpack('<I4s', src.read(8))
        if kind != b'BIN\0':
            raise ValueError('Expected embedded glTF buffer')
        buf = src.read(length)
    node, = doc['nodes']
    primitive, = doc['meshes'][node['mesh']]['primitives']
    if primitive.get('mode', 4) != 4 or set(node) - {'mesh', 'name'}:
        raise ValueError('Expected a neutral single mesh of triangles')

    def read(idx):
        attr = doc['accessors'][idx]
        view = doc['bufferViews'][attr['bufferView']]
        fmt = struct.Struct('<' + {'VEC2': '2', 'VEC3': '3', 'SCALAR': '1'}[attr['type']]
                            + {5126: 'f', 5123: 'H', 5125: 'I'}[attr['componentType']])
        start = attr.get('byteOffset', 0) + view.get('byteOffset', 0)
        stride = view.get('byteStride', fmt.size)
        return [fmt.unpack_from(buf, start + i*stride) for i in range(attr['count'])]

    attrs = primitive['attributes']
    p, n, uv = [read(attrs[key]) for key in ('POSITION', 'NORMAL', 'TEXCOORD_0')]
    indices = [i for i, in read(primitive['indices'])]
    if not (len(p) == len(n) == len(uv) and len(indices) % 3 == 0 and max(indices) < len(p)):
        raise ValueError('Invalid triangle mesh')
    return p, n, uv, indices


def smooth(a, b, x):
    t = max(0., min(1., (x - a) / (b - a)))
    return t*t*(3 - 2*t)


def curve(x, points):
    for (a, va), (b, vb) in zip(points, points[1:]):
        if x <= b:
            return va + (vb - va) * (x - a) / (b - a)
    return points[-1][1]


def shoe_axis(points, side):
    # Correct out-turned footwear before posing. Centre on the ankle, not
    # the full shoe, so the heel/toe rocker matches Life.h.
    shoe = [(x, y*side) for x,y,z in points if z < 87 and y*side > 0]
    heel = min(x for x,y in shoe)
    toe = max(x for x,y in shoe)

    def mid(x):
        sample = [y for u,y in shoe if abs(x-u)<25]
        return (min(sample)+max(sample))/2

    return heel, toe, mid(heel), mid(toe)


def fit(style, src, shins):
    # glTF faces +Z with +Y up. Reflect across handedness for Unreal.
    floor = min(y for x,y,z in src)
    points = [(1000*z, -1000*x, 1000*(y-floor)) for x,y,z in src]
    crown = max(z for x,y,z in points)
    axes = [shoe_axis(points, s) for s in (-1,1)]
    la,ra,lk,rk,calf,knee,hip,shoulder,kn,hp,sh = LANDMARKS[style]
    heights = [(0,0),(87,77),(kn,491),(hp,910),(sh,1424),(crown,1810)]
    fitted, weights = [], []
    for idx,(x,y,z) in enumerate(points):
        right = int(y > 0)
        sign = right*2-1
        heel,toe,rear,front = axes[right]
        boot = 1-smooth(103,260,z)
        scale = .92
        centre = curve(z, [(0,calf),(300,calf),(kn,knee),(hp,hip),(sh,shoulder),(crown,shoulder)])
        forward = (x-centre)*scale
        foot = -76 + 244*(x-heel)/(toe-heel)
        forward += boot*(foot-forward)
        lateral = abs(y)
        axis = curve(z, [(0,(la,ra)[right]),(280,(la,ra)[right]),
                         (kn,(lk,rk)[right]),(hp,95)])
        shoe = rear+(front-rear)*(x-heel)/(toe-heel)
        axis += boot*(shoe-axis)
        # Ease the stance correction away from the inseam and coat hems.
        move = (1-smooth(585,875,z))*smooth(0,53,lateral)
        if style == 0 and idx not in shins:
            move = 0
        width = lateral*scale + move*(89-axis*scale)
        h = curve(z, heights)
        if idx in shins:
            # The scan ends at the hem. Continue the leg into the skirt
            # to avoid a gap as the foot sweeps forward under the cloth.
            h += 202*max(0., (z-142)/154)
            width += 6*smooth(140,230,z)
        arm = 0.
        if style == 3:
            # This model alone has relaxed, free arms. The other five have
            # clasped hands or arms fused into pockets. Keep those poses.
            edge = curve(z, [(0,222),(893,221),(1090,178),(1280,166),(1500,170)])
            arm = smooth(edge-15,edge+15,lateral)*smooth(770,838,z)*(1-smooth(1410,1540,z))
            width += arm*(185-curve(h,[(0,233),(820,233),(1117,208),(1424,180)]))
            forward -= arm*curve(h,[(0,44),(820,44),(1117,-10),(1424,0)])
        fitted.append((.001*forward,.001*width*sign,.001*h))

        chest = smooth(928,1105,h)
        thigh = 1-smooth(765,956,h)
        shoe_weight = 1-smooth(79,158,h)
        lower = 1-smooth(418,565,h)
        elbow = 1-smooth(1054,1187,h)
        # Use both legs to drive the skirt instead of splitting it at
        # the centreline, keeping the fabric joining the ankles intact.
        seam = 13 + 47*smooth(657,898,h)
        if style == 0 and idx not in shins:
            # The scan is closed across the underside of the skirt. Blend
            # across that entire disc, including its front and back edges.
            seam += 360
            lower *= .8 - .68*smooth(-170,170,forward)
        split = smooth(-seam,seam,y)
        w = [0.]*12
        w[0] = (1-arm)*(1-thigh)*(1-chest)
        w[11] = (1-arm)*(1-thigh)*chest
        w[3+right] = arm*(1-elbow)
        w[7+right] = arm*elbow
        for i,fraction in enumerate((1-split,split)):
            lead = (1-arm)*thigh*fraction
            w[1+i] = lead*(1-lower)
            w[5+i] = lead*lower*(1-shoe_weight)
            w[9+i] = lead*lower*shoe_weight
        weights.append(w)
    return fitted, weights


def neighbours(points, indices):
    graph = [set() for _ in points]
    for a,b,c in zip(*[iter(indices)]*3):
        graph[a].update((b,c))
        graph[b].update((a,c))
        graph[c].update((a,b))
    return [sorted(n) for n in graph]


def relax(graph, weights):
    # Positive, normalized diffusion on the welded surface. Never couple
    # disconnected limbs merely because they lie near each other in space.
    changes = [i for i,row in enumerate(graph) if any(weights[i]!=weights[j] for j in row)]
    for _ in range(5):
        updated = weights[:]
        for i in changes:
            row = graph[i]
            accum = [0.]*12
            for j in row:
                for k,v in enumerate(weights[j]):
                    accum[k] += v
            updated[i] = [.5*(a+b/len(row)) for a,b in zip(weights[i],accum)]
        weights = updated
    return weights


def normals(points,indices):
    # The handedness swap is the winding reversal Unreal needs. Rebuild
    # area-weighted normals after fitting rather than retaining scan normals.
    result = [[0.,0.,0.] for _ in points]
    for a,b,c in zip(*[iter(indices)]*3):
        x,y,z = points[a]
        u,v,w = points[b]
        r,s,t = points[c]
        u,v,w = u-x,v-y,w-z
        r,s,t = r-x,s-y,t-z
        nx,ny,nz = s*w-t*v,t*u-r*w,r*v-s*u
        for i in (a,b,c):
            result[i][0] += nx
            result[i][1] += ny
            result[i][2] += nz
    return [tuple(x/math.hypot(*p) for x in p) if math.hypot(*p)>1e-10 else None for p in result]


def release_sleeve(src, norm, uv, indices):
    """Unstitch Walker3's inner left sleeve from the torso below the elbow.

    Cut the single strip that bridges the two surfaces. Preserve all outer
    UV islands and close each side independently, joining them at the armpit.
    Return the arm membership of each welded source vertex below the cut.
    """
    floor = min(y for x,y,z in src)
    ids = {}
    links = [ids.setdefault(p,len(ids)) for p in src]
    pos = [(z*1000.,x*1000.,(y-floor)*1000.) for x,y,z in ids]
    seam = [(0,222),(970,217),(1030,205),(1100,189),(1200,165)]
    sleeve = [y > curve(z,seam) for x,y,z in pos]
    cut, keep = set(), []
    for tri in zip(*[iter(indices)]*3):
        welded = [links[k] for k in tri]
        if (all(800 < pos[i][2] < 1180 for i in welded) and
                0 < sum(sleeve[i] for i in welded) < 3):
            for a,b in zip(welded,welded[1:]+welded[:1]):
                if (b,a) in cut:
                    cut.remove((b,a))
                else:
                    cut.add((a,b))
        else:
            keep.extend(tri)
    # The border contains two arcs and two short edges at the underarm.
    edges = dict(cut)
    if len(edges) != len(cut) or not edges:
        raise ValueError('Expected one welded sleeve boundary')
    begin, = [b for a,b in cut if sleeve[b] and not sleeve[a]]
    loop = [begin]
    while edges and edges[loop[-1]] != begin:
        loop.append(edges.pop(loop[-1]))
    if len(edges)!=1 or len(loop)<30:
        raise ValueError('Unexpected holes in sleeve')
    arm = [i for i in loop if sleeve[i]]
    shirt = [i for i in loop if not sleeve[i]]
    if len(loop)!=50 or loop != arm+shirt:
        raise ValueError('Unexpected branch in sleeve boundary')

    # Sample the underside from a small patch of clean fabric in the chest
    # atlas. Give it its own UV island, preserving normals at the cut.
    texel = min(range(len(src)),key=lambda j: math.dist(pos[links[j]],(142,0,1240)))
    u,v = uv[texel]
    duplicate = {}
    original = list(ids)
    normal = dict(zip(links,norm))
    for i in loop:
        duplicate[i] = len(src)
        src.append(original[i])
        norm.append(normal[i])
        x,y,z = pos[i]
        uv.append((u+x*.000018,v+(1090-z)*.000018))

    indices[:] = keep
    sides = {p: sleeve[i] for p,i in ids.items() if 755 < pos[i][2] < 1180 and pos[i][1]>100}
    return sides, [duplicate[i] for i in arm], [duplicate[i] for i in shirt]


def seal_sleeve(arm, shirt, indices, links, fitted):
    points = {i:fitted[links[i]] for i in arm+shirt}
    def patch(i,j,k):
        indices.extend((i,j,k))

    def turn(a,b,c):
        x,_,z = points[a]
        return (points[b][0]-x)*(points[c][2]-z)-(points[c][0]-x)*(points[b][2]-z)

    # Clip the best-shaped valid ear in the local XZ plane. The rings may be
    # concave, so a fan around a single centre can overlap or invert.
    def cap(ring,sign):
        while len(ring)>3:
            ears = []
            for n,b in enumerate(ring):
                a,c = ring[n-1],ring[(n+1)%len(ring)]
                if sign*turn(a,b,c)<=0:
                    continue
                if any(min(sign*turn(a,b,p),sign*turn(b,c,p),sign*turn(c,a,p))>=0
                       for p in ring if p not in (a,b,c)):
                    continue
                perimeter = sum(math.dist(points[i],points[j]) for i,j in ((a,b),(b,c),(c,a)))
                ears.append((perimeter**2 / abs(turn(a,b,c)),n,a,b,c))
            _,n,a,b,c = min(ears)
            patch(a,b,c)
            ring.pop(n)
        patch(*ring)

    patch(arm[-1],shirt[0],shirt[-1])
    patch(arm[-1],shirt[-1],arm[0])
    cap(arm,1)
    cap(shirt,-1)


def convert(style, path):
    src,norm,uv,indices = unpack(path)
    if style == 3:
        left,sleeve,body = release_sleeve(src, norm, uv, indices)
    # Walker 0 was scanned with the legs welded to a solid skirt bottom.
    # Split triangles at a horizontal section just below the cloth. Preserve
    # UV seams and the scan's original vertex ordering within each island.
    floor = min(p[1] for p in src)
    originals = list(range(len(src)))
    sections = [None]*len(src)
    if style == 0:
        copies = {}
        for i in range(0,len(indices),3):
            leg = min(src[j][1]-floor for j in indices[i:i+3])<.287
            for t in range(i,i+3):
                j = indices[t]
                if sections[j] is None:
                    sections[j] = leg
                elif sections[j] != leg:
                    if j not in copies:
                        copies[j] = len(originals)
                        originals.append(j)
                        sections.append(leg)
                    indices[t] = copies[j]
    ids = {}
    links = [ids.setdefault((leg,src[j]),len(ids)) for leg,j in zip(sections,originals)]
    shins = {idx for (leg,point),idx in ids.items() if leg}
    points,weights = fit(style,[point for leg,point in ids],shins)
    if style == 3:
        # The left sleeve now has separate surfaces. Preserve the relative
        # depth of the fold, easing the full correction into the underarm.
        for p,is_arm in left.items():
            i = ids[None,p]
            x,y,z = points[i]
            factor = 1-smooth(1.066,1.128,z)
            old = weights[i][3]+weights[i][7]
            shift = (1.-old)*factor if is_arm else 0.
            width = .185-curve(z*1000,[(0,233),(820,233),(1117,208),(1424,180)])*.001
            offset = curve(z*1000,[(0,44),(820,44),(1117,-10),(1424,0)])*.001
            # Keep a few millimetres of clearance under the moving sleeve.
            gap = -.010*smooth(.78,.96,z) if is_arm else .004*old
            points[i] = (x-shift*offset,y-shift*width+gap*factor,z)
            elbow = 1-smooth(1.054,1.187,z)
            chest = smooth(.928,1.105,z)
            target = [0.]*12
            if is_arm:
                target[3],target[7] = 1-elbow,elbow
            else:
                target[0],target[11] = 1-chest,chest
            # Preserve the original trousers and hip partition below the belt.
            if is_arm or old>0.:
                weights[i] = [w+(t-w)*factor for w,t in zip(weights[i],target)]

        # Smooth the ragged cut in the local plane, keeping the aperture
        # and the existing UV perimeter. The added UV splits are last.
        ring = [links[i] for i in sleeve+body]
        for _ in range(2):
            current = points[:]
            for k,i in enumerate(ring):
                x,y,z = current[i]
                a,b = current[ring[k-1]],current[ring[(k+1)%len(ring)]]
                points[i] = (.52*x+.24*(a[0]+b[0]),y,.52*z+.24*(a[2]+b[2]))
        seal_sleeve(sleeve,body,indices,links,points)
    welded = [links[j] for j in indices]
    graph = neighbours(points, welded)
    if style == 3:
        # In the scan the right hand is detached from the thigh. Follow the
        # surface from the cuff to just below the armpit. Clear stray weights
        # both ways, so raising the arm cannot drag the hem along with it.
        seed = max((i for i,p in enumerate(points) if .93 < p[2] < .98),
                   key=lambda i: points[i][1])
        arm = {seed}
        queue = [seed]
        for i in queue:
            for j in graph[i]:
                if j not in arm and points[j][2] < 1.194:
                    queue.append(j)
                    arm.add(j)
        if min(points[i][2] for i in arm) < .7 or not 650 < len(arm) < 750:
            raise ValueError('Right arm is no longer isolated below the shoulder')
        for i,(x,y,z) in enumerate(points):
            if z >= 1.194 or y<=0:
                continue
            if i in arm:
                elbow = 1-smooth(1.054,1.187,z)
                missing = 1 - weights[i][8] - weights[i][4]
                points[i] = (x-.044*missing*(1-smooth(1.05,1.12,z)),
                             y+(.185-curve(z*1000,[(0,233),(820,233),(1117,208),(1424,180)])*.001)*missing,z)
                weights[i] = [0.]*12
                weights[i][4] = 1-elbow
                weights[i][8] = elbow
            elif weights[i][8] or weights[i][4]:
                weights[i][11 if z>1.04 else 0] += weights[i][4]+weights[i][8]
                weights[i][4]=weights[i][8]=0.
    weights = relax(graph,weights)
    directions = normals(points,welded)
    data = bytearray(struct.pack('<II',len(links),len(indices)))
    active = set()
    for j,i in enumerate(links):
        x,y,z = norm[originals[j]]
        n = directions[i] or (z,-x,y)
        w = weights[i]
        bones = sorted(range(12),key=w.__getitem__,reverse=True)[:4]
        total = sum(w[b] for b in bones)
        influence = [w[b]/total for b in bones]
        active.update(b for b in bones if w[b]>.01)
        data.extend(VERTEX.pack(*points[i],*n,*uv[originals[j]],*bones,*influence))
    data.extend(struct.pack(f'<{len(indices)}I',*indices))
    target = DEST / f'Walker{style}.bwc'
    target.write_bytes(data)
    print(f'{target.name}: {len(links)} vertices, {len(indices)//3} triangles, {len(active)} bones')


if __name__ == '__main__':
    folder = Path(sys.argv[1]).expanduser() if len(sys.argv)>1 else Path.home() / 'Downloads'
    DEST.mkdir(parents=True,exist_ok=True)
    for number,name in enumerate(NAMES):
        convert(number,folder/f'realistic-young-{name}.glb')

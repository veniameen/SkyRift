"""Bake the two local FBX skin patches sampled by RiftPearlSleeve.inl.

Input is the binary FBX 7.3 body exported with the hero. All joint names,
influence counts and triangle indices come from the file. The component's
corrected inverse binds are applied by the game, never baked into the data.
"""
from pathlib import Path
import math
import struct
import zlib

import numpy as np


ROOT = Path(__file__).resolve().parents[2]
BODY = ROOT / 'Art/Cast/Hero/body.fbx'
OUT = ROOT / 'Source/SkyRift/Private/RiftPearlSleeveGrid.inl'


def read_body():
    data = BODY.read_bytes()
    assert data.startswith(b'Kaydara FBX Binary') and struct.unpack_from('<I', data, 23)[0] == 7300

    def nodes(offset):
        while True:
            end, count, size, length = struct.unpack_from('<IIIB', data, offset)
            if not end:
                return
            offset += 13
            key = data[offset:offset+length].decode()
            offset += length
            children = offset+size
            yield key, properties(offset, count, children), children if children < end else None
            offset = end

    def properties(offset, count, end):
        args = []
        for _ in range(count):
            kind = chr(data[offset])
            offset += 1
            if kind in 'SR':
                n, = struct.unpack_from('<I', data, offset)
                offset += 4
                value = data[offset:offset+n].split(b'\0')[0].decode(errors='ignore')
                offset += n
            elif kind in 'YSRLIFDC':
                fmt = '<'+dict(Y='h', L='q', I='i', F='f', D='d', C='?')[kind]
                value, = struct.unpack_from(fmt, data, offset)
                offset += struct.calcsize(fmt)
            else:
                n, compressed, length = struct.unpack_from('<III', data, offset)
                offset += 12
                raw = data[offset:offset+length]
                offset += length
                dtype = dict(d='<f8', f='<f4', l='<i8', i='<i4', b='B', c='B')[kind]
                value = np.frombuffer(zlib.decompress(raw) if compressed else raw, dtype=dtype)
                assert len(value) == n
            args.append(value)
        assert offset == end
        return args

    names, clusters, links, meshes = {}, {}, [], []
    for key, _, children in nodes(27):
        if key == 'Objects':
            for kind, args, block in nodes(children):
                if kind == 'Model':
                    names[args[0]] = args[1]
                elif kind in ('Geometry', 'Deformer') and block:
                    info = {k: v[0] for k, v, _ in nodes(block) if v}
                    if 'Vertices' in info:
                        meshes.append(info)
                    if 'Indexes' in info and 'Weights' in info:
                        clusters[args[0]] = info
        elif key == 'Connections':
            links = [(v[1], v[2]) for k, v, _ in nodes(children) if k == 'C' and v[0] == 'OO']
    mesh = max(meshes, key=lambda m: len(m['Vertices']))
    vertices = mesh['Vertices'].reshape(-1, 3)*[1., -1., 1.]
    indices = mesh['PolygonVertexIndex'].reshape(-1, 3)
    assert (indices[:, :2] >= 0).all() and (indices[:, 2] < 0).all()
    triangles = np.where(indices < 0, -indices-1, indices)
    weights = [[] for _ in vertices]
    for joint, cluster in links:
        if joint in names and cluster in clusters:
            skin = clusters[cluster]
            assert len(skin['Indexes']) == len(skin['Weights'])
            for i, w in zip(skin['Indexes'], skin['Weights']):
                if w > 0:
                    weights[i].append((names[joint], float(w)))
    return vertices, triangles, weights


def patch(vertices, triangles, weights, sign):
    root = np.array([sign*19.6664, -4.1355, 146.1251])
    direction = np.array([sign*37.3162, -3.3507, 123.0001])-root
    direction /= np.linalg.norm(direction)
    outer = np.cross(direction, [0., 1., 0.])*sign
    outer /= np.linalg.norm(outer)
    front = np.cross(outer, direction)*sign
    x, y, t = np.einsum('ab,bc->ac', vertices-root, np.column_stack([outer, front, direction])).T
    u = 6*np.arctan2(x, y)
    r = np.hypot(x, y)
    # Include the cap back to the shoulder seam. Ray hits still come from
    # the original body triangles with the exact same skin weights.
    keep = ((t[triangles].min(1) < 25.3) & (t[triangles].max(1) > -3.5) &
            (u[triangles].min(1) < 12.9) & (u[triangles].max(1) > -4.9) &
            (np.ptp(u[triangles], axis=1) < 6*math.pi) & (r[triangles].min(1) < 13))
    faces = triangles[keep].copy()
    a, b, c = vertices[faces].transpose(1, 0, 2)
    facing = np.einsum('ij,ij->i', np.cross(b-a, c-a), a-root-t[faces[:, 0], None]*direction)
    reverse = facing < 0
    faces[reverse] = faces[reverse][:, [0, 2, 1]]
    ids = np.unique(faces)
    names = sorted({bone for i in ids for bone, _ in weights[i]})
    points, influences, cells = [], [], []
    for i in ids:
        bones, factors = zip(*weights[i])
        assert abs(sum(factors)-1) < 1.e-5 and len(bones) <= 8
        packed = np.rint(np.array(factors)*65535).astype(int)
        packed[np.argmax(packed)] += 65535-int(packed.sum())
        assert (packed >= 0).all() and sum(packed) == 65535
        points.append((*np.rint(vertices[i]*10000).astype(int), len(influences), len(bones)))
        influences.extend((names.index(k), w) for k, w in zip(bones, packed))
    assert len(names) < 256 and len(influences) < 65536 and len(faces) < 65536
    for f in faces:
        # Conservative chart-space bounds skip irrelevant triangles at bind time.
        bounds = [math.floor(100*u[f].min())-1, math.ceil(100*u[f].max())+1,
                  math.floor(100*t[f].min())-1, math.ceil(100*t[f].max())+1]
        cells.append((*np.searchsorted(ids, f), *bounds))
    return names, points, influences, cells


def bake():
    body = read_body()
    lines = ['// Generated from Art/Cast/Hero/body.fbx by Tools/cast/pearl_sleeve.py.',
             '// Positions are in 0.0001 cm. Weights sum to 65535 per control point.']
    for label, sign in [('Left', 1), ('Right', -1)]:
        names, points, influences, cells = patch(*body, sign)
        print(label, len(names), 'joints,', len(points), 'points,', len(cells), 'triangles')
        lines.append('static constexpr const TCHAR* '+label+'Rig[]={')
        lines.extend('    TEXT("'+name+'"),' for name in names)
        lines.append('};')
        for kind, key, rows, step in [('Point', 'Points', points, 3), ('Influence', 'Skin', influences, 10),
                                     ('Triangle', 'Faces', cells, 3)]:
            lines.append(f'static constexpr {kind} {label}{key}[]={{')
            for start in range(0, len(rows), step):
                lines.append('    '+''.join('{'+','.join(map(str, row))+'},' for row in rows[start:start+step]))
            lines.append('};')
    OUT.write_text('\n'.join(lines)+'\n')


if __name__ == '__main__':
    bake()

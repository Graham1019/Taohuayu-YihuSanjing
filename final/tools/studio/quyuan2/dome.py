"""Measure directional sky weight and clearance around the Quyuan porch samples.

Run from the project root. Clearance uses every installed pavilion and tea
room triangle. This is a geometry check, independent of the sky colour.
"""
import argparse
import math
from pathlib import Path
import re
import struct
import sys
import zlib
import numpy as np

HERE = Path(__file__).resolve().parent
FINAL = HERE.parents[2]
sys.path[:0] = [str(FINAL / 'art' / 'architecture'), str(FINAL / 'art' / 'botany' / 'redwood')]
import registration
from measure import mesh


def clearance(p, triangles):
    # Broad phase. A point farther than 1 m from the AABB of a triangle
    # cannot beat a returned sub-metre nearest point.
    m = np.maximum(triangles.min(1) - p, p - triangles.max(1))
    test = triangles[np.max(m, axis=1) < 1.]
    a, b, c = test.transpose(1, 0, 2).astype(float)
    n = np.cross(b-a, c-a)

    def dot(x, y):
        return np.sum(x*y, axis=1)

    inside = np.ones(len(a), dtype=bool)
    d = np.ones(len(a))
    for v, w in [(a, b), (b, c), (c, a)]:
        e = w-v
        r = p-v
        inside &= dot(np.cross(e, r), n) >= 0.
        t = np.clip(dot(e, r)/dot(e, e), 0., 1.)
        q = r-e*t[:, None]
        d = np.minimum(d, dot(q, q))
    plane = dot(n, p-a)**2/dot(n, n)
    best = np.minimum(d, np.where(inside, plane, 1.))
    if len(best) and np.min(best) < 1.:
        return float(np.sqrt(np.min(best)))
    return 1.


def audit(root):
    source = (FINAL / 'tools' / 'westlake' / 'porch.cpp').read_text()
    drawing = source.split('vec3 pins[]=', 1)[1].split(';', 1)[0]
    points = [tuple(map(float, p)) for p in re.findall(
        r'\{(-?[\d.]+)f,(-?[\d.]+)f,(-?[\d.]+)f\}', drawing)]
    data = (root / 'porch.bin').read_bytes()
    header = struct.unpack('<4I', data[:16])
    if header != (0x31544c57, 512, len(points), zlib.crc32(data[16:])):
        raise ValueError('Unexpected WLT1 header or checksum')
    sky = np.frombuffer(data, 'u1', offset=16).reshape(len(points), 512, 512, 4)
    weights = np.cos((np.arange(256) + .5)*math.pi/512.)
    upper = np.average(sky[:, 256:, :, 3].mean(2), axis=1, weights=weights)/255.
    surfaces = []
    for tag, angle, height in (('qy', registration.FRAME_ANGLE, registration.STAGE),
                               ('quay', registration.TERRACE_ANGLE, registration.TERRACE)):
        paths = [root / 'architecture' / f'{tag}-{suffix}.wlm' for suffix in 'smdf']
        shapes = np.vstack([mesh(path)['p'] for path in paths])[:, :, [0, 2, 1]]
        shapes[:, :, 1] *= -1.
        surfaces.append((angle, height, shapes))
    print('layer,east_m,height_m,south_m,clearance_mm,upper_sky_fraction')
    for j, (x, h, z) in enumerate(points):
        dist = min(clearance(registration.local((x, -z, h), a, y), t) for a, y, t in surfaces)
        if not 0. < dist < 1.:
            raise ValueError(f'Recheck architecture alignment at {(x, h, z)}')
        print(f'{25+j},{x},{h},{z},{dist*1000:.3f},{upper[j]:.6f}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--studio', type=Path, default=FINAL / 'assets' / 'studio')
    audit(parser.parse_args().studio)

"""Project the two fixed spans into the existing survey. No optimization or images.

Run 'python3 optics.py > survey.csv' from this directory. The only inputs are the
source-controlled lens table and the two local span profiles. All residuals are
projection minus reading, at the specified image size. A blank is unobserved.
"""
import csv
from pathlib import Path
from math import sqrt
import sys
from short_arch import EAST, WEST, TOPS

REF = Path(__file__).resolve().parents[2] / 'tools/westlake/camera-audit/reference'
ORIGINAL = {'K1A1558': (3862, 5149), 'K1A1566': (4013, 3010),
            'K1A1575': (4640, 6960), 'T02': (800, 533)}
# Full-frame manual reads, not old fit points. Central vertical slices, top of
# screen / underside / sill / soffit at crown. 1558 is partially occluded.
READ = {'K1A1575': (3740, 4670, 4775, 4801, 4975),
        'K1A1566': (1450, 2247, 2274, 2281, 2329),
        'K1A1558': (692, 2626, None, None, 2694),
        'T02': (327, 344, 366, 374, None)}


def norm(v):
    length = sqrt(sum(x*x for x in v))
    return tuple(x/length for x in v)


def lens_table():
    with (REF / 'lotus_lenses.csv').open(encoding='utf-8-sig') as f:
        return {r['view']: r for r in csv.DictReader(f) if r['source'] == 'reconstruction'}


def project(lens, point, size=None):
    eye = [float(lens[c]) for c in 'xyz']
    ray = [p - q for p, q in zip(point, eye)]
    f = norm([float(lens['aim_'+c])-q for c, q in zip('xyz', eye)])
    r = norm((-f[2], 0, f[0]))
    u = (-r[2]*f[1], r[2]*f[0]-r[0]*f[2], r[0]*f[1])
    def dot(v):
        return sum(a*b for a, b in zip(ray, v))
    depth = dot(f)
    sx, sy = float(lens['width']), float(lens['height'])
    w, h = size or (sx, sy)
    k = float(lens['focal_px']) / depth
    return w*.5 + k*w/sx*dot(r), h*.5 - k*h/sy*dot(u), depth


def rows():
    for key, lens in lens_table().items():
        name = key.split('-')[0]
        w, h = int(lens['width']), int(lens['height'])
        def point(label, span, xyz, observed, use='fit', size=(w,h)):
            x, y, depth = project(lens, span.world(*xyz), size)
            ox, oy = observed
            return [key, *size, use, label, span.key, depth, ox, oy, x, y,
                    None if ox is None else x-ox, None if oy is None else y-oy]
        B = EAST
        axis = {'K1A1558':101, 'K1A1566':328, 'K1A1575':430}
        if name in axis:
            yield point('axis', B, (0, B.crest if name=='K1A1558' else B.cap, 0),
                        (axis[name], None))
        if name == 'K1A1558':
            yield point('axis', WEST, (0, WEST.crest, 0), (6, None))
            yield point('rear_handrail', WEST, (0, WEST.cap-.042, -WEST.width),
                        (None, 2632), 'check', ORIGINAL[name])
            yield point('rear_soffit', WEST, (0, WEST.spring+WEST.r, -WEST.side),
                        (None, 2661), 'check', ORIGINAL[name])
        if name == 'O02':
            yield point('axis', B, (0, B.crest, 0), (None,None), 'off_frame')
            continue
        if name == 'T02':
            for side, reads in ((-1,(133,236)),(1,(273,380))):
                for sign, x in zip((-1,1), reads):
                    label = ('near' if side>0 else 'far') + ('_north' if sign<0 else '_south')
                    yield point(label, B, (B.half*sign, B.cap, side*B.width), (x,336))
            for i, read in enumerate(((498,397),(586,398),(712,397))):
                yield point('south_'+str(i), B, (B.stations(1)[i], 1.741 if i else 1.769,
                                                B.width), read)
        s = 1 if name == 'T02' else -1
        top, bottom, sill = TOPS[s]
        xy = ORIGINAL[name]
        x, a, b, c, d = READ[name]
        for label, y, read in [('coping', top, a), ('board_bottom', bottom, b),
                               ('sill', sill, c)]:
            yield point(label, B, (0,B.crest+y,s*B.width), (x if label=='coping' else None,read),
                        'profile' if read else 'obscured', xy)
        yield point('soffit', B, (0,B.spring+B.r,s*B.side), (None,d),
                    'check' if d else 'obscured', xy)


if __name__ == '__main__':
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow('view,width,height,use,feature,span,depth_m,read_u,read_v,project_u,project_v,du,dv'.split(','))
    for row in rows():
        writer.writerow([round(v,3) if isinstance(v, float) else v for v in row])

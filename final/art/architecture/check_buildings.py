"""Check the actual WLM1 files and cast rays against all assembled layers.

Blender -b --factory-startup -t 1 --python-exit-code 1 -P check_buildings.py -- OUTPUT.json
No scene generation, edits, external modules, GL or game-side proxy data are used.
Coordinates are local east, height, south in metres throughout this file.
"""
from __future__ import annotations
from hashlib import sha256
from math import pi, tan
from pathlib import Path
import json
import struct
import sys
import zlib

from mathutils import Vector
from mathutils.bvhtree import BVHTree
import numpy as np

HERE = Path(__file__).resolve().parent
COOKED = HERE.parents[1]/'assets'/'studio'/'architecture'
AUDIT = HERE.parent/'audit'/'architecture'
HEADER = struct.Struct('<4sIIII6f')
LAYERS = 'smdf'
MODELS = ('qy', 'quay', 'ph-hall', 'ph-quay', 'liulang', 'jiuyao', 'fuxing',
          'np-gate', 'np-west', 'lf1', 'lf2', 'lf3', 'lf4', 'lf5', 'lf-stone')


def inspect(label):
    info = json.loads((AUDIT/(label+'.json')).read_text())
    raw = (COOKED/(label+'.wlm')).read_bytes()
    magic, stride, n, count, crc, *bounds = HEADER.unpack_from(raw)
    assert (magic, stride) == (b'WLM1', 40) and n > 0 and count % 3 == 0, label
    assert len(raw) == HEADER.size+n*stride+count*4 == info['bytes'], label
    assert count == info['triangles']*3 and n == info['vertex_count'], label
    assert zlib.crc32(raw[HEADER.size:]) == crc and sha256(raw).hexdigest() == info['sha256'], label
    assert info['axis'] == 'E,U,S' and info['unit'] == 'm' and info['id'] == 'architecture/'+label
    src = HERE/info['source']
    assert src.parent == HERE and src.suffix == '.blend' and sha256(src.read_bytes()).hexdigest() == info['source_sha256'], label
    for name in ('degenerate_rejected', 'coincident_triangles', 'uv_flat', 'uv_repaired', 'opposed_normals'):
        assert not info[name], (label, name)
    p = np.ndarray((n,3), '<f4', raw, HEADER.size, strides=(stride,4))
    uv = np.ndarray((n,2), '<f4', raw, HEADER.size+20, strides=(stride,4))
    kind = np.ndarray(n, 'u1', raw, HEADER.size+18, strides=(stride,))
    part = np.ndarray(n, '<f4', raw, HEADER.size+32, strides=(stride,))
    faces = np.frombuffer(raw, '<u4', count, HEADER.size+n*stride).reshape(-1,3)
    assert np.isfinite(p).all() and np.isfinite(uv).all() and int(faces.max()) < n, label
    assert np.array_equal(np.r_[p.min(0),p.max(0)], bounds), label
    for attr in (kind,part):
        assert np.equal(attr[faces],attr[faces[:,:1]]).all(), label
    return p, faces, info


def model(key):
    points, triangles, sizes = [], [], []
    master = ''
    size = 0
    for layer in LAYERS:
        p, tri, meta = inspect(key+'-'+layer)
        assert master in ('',meta['source']), key
        master = meta['source']
        triangles.extend((tri+len(points)).tolist())
        points.extend(p.tolist())
        sizes.append(len(tri))
        size += meta['bytes']
    sectors = 8 if key.startswith('lf') else 1
    data = dict(source=master, wlm_bytes=size, triangles=dict(zip(LAYERS,sizes)), sectors=sectors,
                assembled_triangles=sum(sizes)*sectors)
    return BVHTree.FromPolygons(points,triangles,all_triangles=True), data


class Tests:
    """Positive and negative controls. Only the named WLM is present for each test."""
    def __init__(self,tree):
        self.tree = tree
        self.results = {}

    def aperture(self,name,x,h,z,w,height,axis,depth,limits,circle=False):
        # Orthogonal grid samples at cell centres, excluding anything past the wall.
        right = Vector((1,0,0)) if axis == 2 else Vector((0,0,1))
        up = Vector((0,1,0))
        direction = Vector((0,0,1)) if axis == 2 else Vector((1,0,0))
        start = Vector((x,h,z))-direction*(depth*.5)
        passed = total = 0
        for i in range(83):
            for j in range(41):
                u=(i+.5)/83.-.5
                v=(j+.5)/41.-.5
                if circle and u*u+v*v>.25:
                    continue
                point=start+right*(u*w)+up*(v*height)
                hit=self.tree.ray_cast(point,direction,depth)
                total+=1
                if hit[0] is None:
                    passed+=1
        fraction=passed/total
        self.results[name] = dict(clear=passed, rays=total, fraction=round(fraction,5))
        assert limits[0]<=fraction<=limits[1], (name, self.results[name], limits)

    def surface(self,name,positions,y,tolerance):
        diffs=[]
        for x,z in positions:
            point=Vector((x,y+.22,z))
            hit=self.tree.ray_cast(point,Vector((0,-1,0)),.41)[0]
            assert hit is not None, (name,x,z)
            diffs.append(abs(hit.y-y))
        self.results[name]=dict(samples=len(diffs),max_error_m=round(max(diffs),6))
        assert max(diffs)<=tolerance, (name,diffs)

    def cover(self,name,positions):
        heights=[]
        for x,z in positions:
            hit=self.tree.ray_cast(Vector((x,1.57,z)),Vector((0,1,0)),12.)[0]
            assert hit is not None and hit.y>2., (name,x,z,hit)
            heights.append(hit.y)
        self.results[name]=dict(samples=len(positions),min_underside_m=round(min(heights),5),
                                max_underside_m=round(max(heights),5))


def test(key,tree):
    t=Tests(tree)
    opened=(1.,1.)
    solid=(0.,0.)
    if key=='qy':
        t.aperture('under apron',0,.5-2.005,1.,3.22,.62,2,10.,opened)
        for x in (-3.036,-1.987,1.987,3.036):
            t.aperture(f'waterline foot {x}',x,.413-2.005,4.5,.113,.127,2,3.,solid)
        t.surface('stage',[(x,-.117) for x in (-2.17,-1.03,0.,1.607,2.181)],0.,.012)
    elif key=='quay':
        t.surface('tea landing',[(12.159,-.127),(12.159,-2.16),(12.159,-4.11),
                                (5.91,-1.712),(10.1,3.17)],0.,.012)
    elif key=='ph-hall':
        t.aperture('west lower lattice',-7.19,.595,-7,3.43,.288,0,.65,(.15,.92))
        t.aperture('west upper lattice',-7.19,2.4195,-7,3.43,.307,0,.65,(.15,.92))
        t.aperture('west middle opening',-7.19,1.6035,-7,3.35,1.267,0,.65,(.99,1.))
        t.aperture('west inside corner hooks',-7.19,1.6035,-7,2.95,1.267,0,.65,opened)
        t.cover('central hall',[(0,0),(.4,-.5),(.27,1.12)])
    elif key=='ph-quay':
        t.aperture('south guard',0,.427,16.52,22.99,.342,2,.53,(.38,.93))
        for side in (-1,1):
            t.aperture('end guard '+str(side),side*11.5,.427,11.08,10.77,.342,0,.53,(.38,.93))
        t.surface('quay',[(.344,11.239),(-2.31,10.728),(5.67,12.08),(-4.812,14.11)],0,.015)
    elif key=='liulang':
        for x in (-7.73,-4.584,0,4.584,7.73):
            t.aperture('lane '+str(x),x,1.44,0,3.9 if x==0 else 1.63,2.28,2,7.2,opened)
        t.cover('gate',[(.03,-.5),(-1.33,1.42),(.36,1.)])
        t.surface('paving',[(x,.714) for x in (-7.73,-4.584,.13,4.584,7.73)],0,.016)
    elif key=='jiuyao':
        t.aperture('east door',3.81,1.185,0,1.02,1.47,0,2.11,opened)
        t.aperture('north door',0,1.185,-2.905,1.02,1.47,2,1.39,opened)
        t.cover('tea and porch',[(.4,.35),(2.102,.02),(3.939,.015)])
    elif key=='fuxing':
        t.surface('centre court',[(6.45,z) for z in (-2.431,3.164,6.,9.318,14.032,18.23)],0,.018)
        for j,(start,run,level,rise,count) in enumerate(((-4.014,2.74,0.,1.31,9),(27.324,1.699,-.73,.73,5))):
            for i in range(count):
                z=start-run*(i+.5)/count
                t.surface(f'flight {j+1} step {i+1}',[(6.45+x,z) for x in (-.953,0,.953)],level+rise*(i+1)/count,.02)
        t.cover('main gate',[(6.45,21.414),(6.433,18.171)])
    elif key=='np-gate':
        for side in (-1,1):
            for end in (-1,1):
                x=side*8.119
                z=end*9.466
                t.aperture(f'roundel {side} {end}',x,2.582,z,1.72,1.72,2,1.4,(.2,.9),True)
                t.aperture(f'solid wall {side} {end}',x+1.972,2.582,z,.68,1.29,2,1.4,solid)
        t.aperture('main doors',0,1.47,0,1.8,2.25,2,22.,opened)
        t.cover('gate',[(0,0),(.27,-7.83),(-.5,8.51)])
    elif key=='np-west':
        t.aperture('porch',0,1.47,-1.246,1.95,2.25,2,1.42,opened)
        t.cover('shelter',[(0,-1.276),(.48,-1.13)])
        t.surface('plinth',[(x,-1.208) for x in (-.81,-.34,.42,.87)],0,.018)
    elif key=='lf-stone':
        t.surface('terrace',[(x,z) for x in (-1.178,.463,3.262) for z in (17.21,20.687,24.497,26.237)],0,.044)
        # The 18-mm joints expose the native C++ bedding slab. Test an open
        # joint and the two upper stone faces, without adding an opaque mask.
        z=26.237
        seam=z*tan(pi/8)*2/7.
        assert tree.ray_cast(Vector((seam,.18,z)),Vector((0,-1,0)),.25)[0] is None
        t.surface('joint shoulders at 30 mm',[(seam+offset,z) for offset in (-.03,.03)],0,.044)
    elif key.startswith('lf'):
        i=int(key[-1])-1
        radius=.5*((12.011,9.404,8.963,8.572,7.905)[i]+(15.371,12.031,11.633,11.053,10.582)[i]-.439)
        points=[(u*radius*tan(pi/8),radius) for u in (-.971,-.874,-.421,-.177,.111,.5,.861,.978)]
        t.surface('gallery',points,0,.03)
        t.cover('soffit',points)
        t.aperture('gallery aisle',0,1.174,radius,.535,1.995,0,1.96*radius*tan(pi/8),opened)
    return t.results


def main(dst):
    records={}
    for key in MODELS:
        tree,meta=model(key)
        meta['checks']=test(key,tree)
        records[key]=meta
        del tree
    assert len({data['source'] for data in records.values()})==len(records)
    result=dict(unit='m',axis='E,U,S',models=records,master_count=len(records),
                layer_count=len(records)*len(LAYERS),checks=sum(len(q['checks']) for q in records.values()),
                total_wlm_bytes=sum(q['wlm_bytes'] for q in records.values()),
                total_source_triangles=sum(sum(q['triangles'].values()) for q in records.values()),
                total_assembled_triangles=sum(q['assembled_triangles'] for q in records.values()))
    dst.write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print({k:v for k,v in result.items() if k!='models'})


if __name__=='__main__':
    main(Path(sys.argv[sys.argv.index('--')+1]))

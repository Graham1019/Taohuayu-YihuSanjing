"""Check the installed WLM rather than a parallel mesh. Run with Python + NumPy."""
import argparse
import json
import math
from pathlib import Path
import struct
import sys
import zlib
import numpy as np
from short_arch import EAST, WEST

FINAL = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(FINAL/'tools/studio'))
from cook import format_v1


def read(root, key):
    payload = (root/(key+'.wlm')).read_bytes()
    magic,stride,nv,ni,crc = struct.unpack_from('<4sIIII',payload)
    assert magic == b'WLM1' and stride == format_v1.itemsize
    assert len(payload)==44+stride*nv+4*ni and crc==zlib.crc32(payload[44:])
    vertices = np.frombuffer(payload, dtype=format_v1, count=nv, offset=44)
    ids = np.frombuffer(payload, dtype='<u4', count=ni, offset=44+stride*nv)
    assert (ids<nv).all() and ni%3==0
    p, n = vertices['p'].astype('d'), vertices['n'].astype('d')/32767.
    assert np.isfinite(p).all() and np.isfinite(vertices['uv']).all()
    assert np.max(abs(np.linalg.norm(n,axis=1)-1.))<.001
    assert np.max(abs(np.sum(n*vertices['t'][:,:3]/127,axis=1)))<.014
    q = p[ids].reshape(-1,3,3)
    area = np.cross(q[:,1]-q[:,0], q[:,2]-q[:,0])
    assert np.linalg.norm(area,axis=1).min()>1.e-11
    assert np.min(np.sum(n[ids].reshape(-1,3,3).mean(1)*area,axis=1))>-1.e-8
    uv = vertices['uv'][ids].reshape(-1,3,2)
    assert np.abs(np.linalg.det(uv[:,1:]-uv[:,:1])).min()>1.e-12
    assert np.max(np.ptp(vertices['part'][ids].reshape(-1,3),axis=1))<1.e-5
    return q


class Slice:
    """All triangle hits for a line parallel to one principal axis."""

    def __init__(self, faces, axis):
        q = faces[:,:,[i for i in range(3) if i!=axis]+[axis]]
        a,ab,ac = q[:,0], q[:,1]-q[:,0], q[:,2]-q[:,0]
        det = ab[:,0]*ac[:,1]-ab[:,1]*ac[:,0]
        ok = np.abs(det)>1.e-12
        self.base, self.ab, self.ac, self.det = a[ok],ab[ok],ac[ok],det[ok]
        self.lo = np.min(q[ok,:,:2],axis=1)-1.e-8
        self.hi = np.max(q[ok,:,:2],axis=1)+1.e-8

    def at(self,x,y):
        select = (x>=self.lo[:,0]) & (x<=self.hi[:,0]) & (y>=self.lo[:,1]) & (y<=self.hi[:,1])
        a,u,v,d = self.base[select],self.ab[select],self.ac[select],self.det[select]
        i,j = x-a[:,0], y-a[:,1]
        b = (i*v[:,1]-j*v[:,0])/d
        c = (j*u[:,0]-i*u[:,1])/d
        inside = (b>-.000001) & (c>-.000001) & (b+c<1.000001)
        return (a[:,2]+b*u[:,2]+c*v[:,2])[inside]


def validate(root,B):
    faces = {k:read(root,'bridges/'+B.key+'-'+k) for k in 'smdf'}
    if B==EAST:
        q = read(root,'panel/lotus-crest')
        faces['insert'] = q+np.asarray((0,B.crest,-B.width))
    checks = {}
    for group, parts in [('silhouette',('s','insert')),('complete',tuple(faces))]:
        q = np.concatenate([faces[p] for p in parts if p in faces])
        side = Slice(q,2)
        # A virtual rod across the water must clear the intrados and strike it
        # at the corresponding station 42 mm farther into the ring.
        ribs = 0
        for angle in np.linspace(-1.22,1.22,119):
            x=(B.r-.008)*math.sin(angle)
            y=B.spring+(B.r-.008)*math.cos(angle)
            assert not len(side.at(x,y)), ('free opening',B.key,x,y)
            assert len(side.at((B.r+.042)*math.sin(angle),
                               B.spring+(B.r+.042)*math.cos(angle)))>0,('missing barrel',B.key,angle)
            ribs+=1
        slots = 0
        for s in (-1.,1.):
            def hits(x,y):
                return np.any(s*side.at(x,y)>B.width-.119)
            if B==EAST:
                for x in (-.43,-.12,.09,.37):
                    assert not hits(x,B.crest+.174)
                    assert hits(x,B.crest+.339)
                    slots+=1
                for k in (-1.,1.):
                    for d in (.31,.52,.74,1.08,1.31,1.50):
                        x=k*(B.half+d)
                        assert not hits(x,B.floor(x)+.172),('slot',s,x)
                        assert hits(x,B.floor(x)+.344),('rail',s,x)
                        slots+=1
                    x=k*(B.foot+.76)
                    assert not hits(x,B.level+.19) and hits(x,B.level+.434)
                    slots+=1
            else:
                assert not hits(.136,B.crest+.223) and hits(.136,B.crest+.443)
                slots+=1
        checks[group] = {'triangles':len(q),'clearance_pairs':ribs,'through_solid_pairs':slots}

    # Test small foot contacts, taking a 24 mm patch where a line lands in
    # a mortar joint. The live walker has a much larger radius.
    full = np.concatenate(list(faces.values()))
    keep = (np.abs(full[:,:,2]).min(axis=1)<B.width-.109)
    keep |= np.ptp(full[:,:,2],axis=1)>.7
    walk = Slice(full[keep],1)
    err = []
    for z in (-.516,0.,.516):
        for x in np.arange(-B.north+.012,B.south-.012,.037):
            target = B.floor(x)
            y = max(walk.at(x,z),default=-8.)
            if abs(target-y)>.075:
                y = max(y,max(walk.at(x-.012,z),default=-8.),max(walk.at(x+.012,z),default=-8.))
            err.append(abs(y-target))
            assert abs(y-target)<.075,('tread',B.key,x,z,y,target)
    checks['walking'] = dict(samples=len(err),maximum_delta_mm=round(max(err)*1000,2),
                             p95_delta_mm=round(float(np.percentile(err,95))*1000,2))
    return checks


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path,nargs='?',default=FINAL/'assets/studio')
    args = p.parse_args()
    print(json.dumps({B.key:validate(args.root,B) for B in (EAST,WEST)},indent=2))

"""Audit 5 cooked inlet meshes, original attachment points and source identity.

Requires Python 3 and NumPy. Run from repository root. The original Elder
arrays are scratch data from extract.cpp, not another deployment dependency.
"""
import argparse
import hashlib
import json
import struct
import sys
import zlib
from pathlib import Path

import numpy as np

sys.dont_write_bytecode=True
from stock import Stock

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read(path):
    sys.path.insert(0,str(Path('final/tools/studio').resolve()))
    from cook import format_v1
    with path.open('rb') as f:
        magic,stride,nv,ni,crc,*_=struct.unpack('<4sIIII6f',f.read(44))
        if (magic,stride)!=(b'WLM1',40) or zlib.crc32(f.read())!=crc:raise ValueError(path)
        f.seek(44)
        data=np.fromfile(f,format_v1,nv)
        tri=np.fromfile(f,'<u4',ni).reshape(-1,3)
    return data,tri


def runtime(p):
    return p[..., [0,2,1]]*np.array([1,1,-1],dtype=np.float32)


def points(array):
    return set(map(tuple,np.asarray(array).reshape(-1,3)))


def attachments(data,stock):
    """Recover spray sockets at row zero. A phase alone does not identify
    a twig, since the catalogue repeats phases on independent branches."""
    a=data[data['k']==33]
    uv=np.mod(a['uv']*4.,1.)
    bases=a[np.abs(uv[:,1]-.006)<1e-5]
    spans={}
    for p in bases:
        u=(p['uv'][0]*4.)%1.
        if abs(u-.5)<1e-5:continue
        spans.setdefault(p['part'],[[],[]])[int(u>.5)].append(p['p'])
    centres={}
    for part,(a,b) in spans.items():
        centres[part]=(.5*(np.asarray(a)[:,None]+np.asarray(b)[None,:])).reshape(-1,3)
    errors=[]
    for i in range(225):
        best=[]
        for s in stock.sprays[i*4:(i+1)*4]:
            candidates=centres.get(s.data[0,12])
            if candidates is None:continue
            best.append(np.linalg.norm(candidates-runtime(s.root()),axis=1).min())
        if not best:raise ValueError(f'Missing spray terminal {i}')
        errors.append(min(best))
    maxerr=np.max(errors)
    if maxerr>1.e-5:raise ValueError(f'Displaced terminal {np.argmax(errors)}')
    return len(errors),float(maxerr)


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('original',type=Path,help='Scratch arrays produced by extract.cpp')
    ap.add_argument('source',type=Path,help='Path of the editable Inlet.blend')
    ap.add_argument('assets',type=Path,help='Directory containing studio/botany')
    ap.add_argument('audit',type=Path,help='Directory containing botany/*.json')
    opt=ap.parse_args()
    sha=digest(opt.source)
    stock=Stock(opt.original,0)
    y=stock.v[:,2].max()
    size=0
    print('lod,triangles,vertices,bytes,height_m,anchored_tips,max_error_mm')
    for level in range(5):
        stem=f'qy-inlet-{level}'
        meta=json.loads((opt.audit/'botany'/f'{stem}.json').read_text())
        asset=opt.assets/'studio'/'botany'/f'{stem}.wlm'
        if meta['source_sha256']!=sha or meta['sha256']!=digest(asset):
            raise ValueError(f'{stem} SHA-256 mismatch')
        problems=('coincident_triangles','degenerate_rejected','opposed_normals','uv_flat',
                  'uv_repaired','mirrored_objects')
        if any(meta[key] for key in problems):raise ValueError(f'{stem} geometry audit')
        v,tri=read(asset)
        if len(v)!=meta['vertex_count'] or len(tri)!=meta['triangles']:
            raise ValueError('Inconsistent counts')
        if abs(float(v['p'][:,1].max()-y))>1.e-5:raise ValueError(f'{stem} crown height')
        if set(v['k'].tolist())!=({32,33,43} if not level else {32,33}):
            raise ValueError('Unexpected surface')
        if np.ptp(v['part'][tri],axis=1).max()>1.e-6:
            raise ValueError('Inconsistent face masks')
        if level==0:
            for k in (32,43):
                original=points(runtime(stock.v[stock.v[:,11]==k,:3]))
                if original-points(v['p'][v['k']==k]):raise ValueError(f'Changed L0 structure, material {k}')
        else:
            ref=Stock(opt.original,min(level,3)).bones[0].data[:,:3]
            if points(runtime(ref))-points(v['p'][v['k']==32]):raise ValueError(f'{stem} changed bole')
        n,error=attachments(v,stock)
        size+=meta['bytes']
        print(f'{level},{len(tri)},{len(v)},{meta["bytes"]},{y:.6f},{n},{error*1000:.6f}')
    print('Total WLM bytes',size)
    print('Master SHA-256',sha)

if __name__=='__main__':main()

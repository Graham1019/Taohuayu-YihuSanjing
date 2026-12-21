"""Check actual WLM branches against related ceramic, coping and planting data.

Run bank_probe.py --districts first. All lengths in metres. Uses NumPy only.
"""
from pathlib import Path
from functools import lru_cache
import argparse
import json
import math
import struct
import sys
import zlib
import numpy as np

sys.dont_write_bytecode = True
from checks import read, shelf, report, movement

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/studio'))
from cook import format_v1


@lru_cache(maxsize=12)
def contents(name):
    data=(ROOT/'assets/studio'/(name+'.wlm')).read_bytes()
    magic,size,n,m,h=struct.unpack_from('<4s4I',data)
    if magic!=b'WLM1' or size!=40 or len(data)!=44+n*size+4*m or zlib.crc32(data[44:])!=h:
        raise ValueError(f'{name}: damaged WLM')
    vertices=np.frombuffer(data,dtype=format_v1,count=n,offset=44)
    triangles=np.frombuffer(data,dtype='<u4',offset=44+n*size).reshape(-1,3)
    return vertices, triangles


def triangles(name, kind=None):
    v,t=contents(name)
    if kind is not None:
        t=t[v['k'][t[:,0]]==kind]
    return v['p'][t].astype('f8')


def overlap(a,b):
    """Triangle separating axes, including the shared-plane case."""
    e=np.roll(a,-1,axis=1)-a
    f=np.roll(b,-1,axis=1)-b
    nx,ny=np.cross(e[:,0],e[:,1]),np.cross(f[:,0],f[:,1])
    outside=np.zeros(len(a),dtype=bool)
    for axis in ([nx,ny]+[np.cross(x,y) for x in list(e.transpose(1,0,2))+[nx]
                           for y in list(f.transpose(1,0,2))+[ny]]):
        x=np.einsum('ijk,ik->ij',a,axis)
        y=np.einsum('ijk,ik->ij',b,axis)
        outside|=(x.max(1)<y.min(1)-1.e-15)|(y.max(1)<x.min(1)-1.e-15)
    return ~outside


def crossings(a,b):
    # Axis-aligned broad phase. Numerics use the exported position precision.
    lo=b.min(1);hi=b.max(1)
    keep=((a.max(1)>=lo.min(0))&(a.min(1)<=hi.max(0))).all(1)
    a=a[keep]
    count=0
    for offset in range(0,len(a),128):
        r=a[offset:offset+128]
        i,j=np.nonzero(((r.max(1)[:,None,:]>=lo)&(r.min(1)[:,None,:]<=hi)).all(2))
        if len(j):count+=int(overlap(r[i],b[j]).sum())
    return count


# Existing Huagang quays. Matches the public geometry in lakeside/pool.py.
QUAYS=[(-871.37,1351.6,.986,-.166,8.97,9.814,1.04),
       (-873.16,1341.24,.99,-.14,10.16,11.738,1.066),
       (-864.692,1357.956,.961,-.275,7.72,10.91,1.104),
       (-864.676,1366.465,.986,-.166,5.204,7.277,1.096),
       (-863.421,1372.301,.982,-.188,6.447,7.017,1.121)]


def location(row):
    return tuple(float(row[k]) for k in ['x','y','z','scale','turn'])


def pairings(probe,trees,groups):
    # No hard-coded group IDs. Geometry may have been repacked or extended.
    potmap={}
    for k in range(4):
        name='planter'+str(k)
        meta=json.loads((ROOT/('art/audit/lakeside/'+name+'-0.json')).read_text())
        choices=[g for g,r in groups.items() if int(r[0]['verts'])==meta['vertex_count'] and
                 int(r[0]['tris'])==meta['triangles']]
        if len(choices)!=1:raise ValueError(f'{name}: unmatched ceramic')
        potmap[choices[0]]=name
    pots={};plants={}
    for r in read(probe/'garden.csv'):
        if r['group'] in potmap:pots[location(r)]=potmap[r['group']]
        if r['group'] in trees and r['paint']=='-5':plants[location(r)]=trees[r['group']]
    if plants.keys()!=pots.keys() or len(pots)!=20:raise ValueError('Misaligned plant / pot pair')
    return [(k,pots[k],plants[k]) for k in sorted(pots)]


def outline(vertices,pose):
    x,y,z,scale,turn=pose
    c,s=math.cos(turn),math.sin(turn)
    v=vertices*scale
    wx=x+c*v[:,0]-s*v[:,2]
    wz=z+s*v[:,0]+c*v[:,2]
    wy=y+v[:,1]
    inside=np.zeros(len(wx),bool)
    support=[]
    for a,b,u,t,w,d,h in QUAYS:
        mag=math.hypot(u,t)
        u/=mag;t/=mag
        along=np.abs((wx-a)*u+(wz-b)*t)-w*.5
        across=np.abs((wz-b)*u-(wx-a)*t)-d*.5
        inside|=(np.maximum(along,across)<-.001)&(wy<h-.002)
        if abs((x-a)*u+(z-b)*t)<w*.5 and abs((z-b)*u-(x-a)*t)<d*.5:
            support.append(abs(y-h))
    return int(inside.sum()), min(support,default=999.)


def pots(pairs):
    for pot,name in sorted(set((p,s) for _,p,s in pairs)):
        sites=[site for site,p,s in pairs if s==name and p==pot]
        for lod in range(5):
            key=f'botany/{name}-{lod}'
            plants=triangles(key)
            v,t=contents(key)
            wood=triangles(key,32)
            a=wood.reshape(-1,3)
            b=np.roll(wood,1,axis=1).reshape(-1,3)
            cut=(a[:,1]<.267)&(b[:,1]>=.267)
            a,b=a[cut],b[cut]
            s=(.267-a[:,1])/(b[:,1]-a[:,1])
            # Only bounded crossings on the soil disc are roots. A long
            # terminal hanging outside the pot also passes this elevation.
            cross=a+(b-a)*s[:,None]
            radii=np.linalg.norm(cross[:,[0,2]],axis=-1)
            touched=radii<.225
            reach=float(radii[touched].max(initial=0))
            values=[outline(v['p'].astype('f8'),s) for s in sites]
            hits=sum(a for a,b in values)
            gap=max(b for a,b in values)
            overlap_total=0
            for level in range(3):
                ceramic=triangles(f'lakeside/{pot}-{level}',13)
                overlap_total+=crossings(plants,ceramic)
            yield pot,name,len(sites),lod,int(touched.sum()),round(reach,6),overlap_total,hits,round(gap,6)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('probe',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=False)
    registration,groups=shelf(args.probe,{'Ramblers.blend','Jingci.blend'})
    pairs=pairings(args.probe,registration,groups)
    report(args.output/'sites.csv','E Y S scale angle ceramic plant',
           [(*x,p,s) for x,p,s in pairs])
    rows=list(pots(pairs))
    report(args.output/'ceramic.csv',
           'ceramic plant instances plant_lod root_hits max_cane_radius_m lip_intersections quay_inside foot_gap_m',
           rows)
    report(args.output/'wind.csv',
           'kind season roots samples shown moving toggled peak_m below_origin_peak_m min_margin_m',
           movement(args.probe,registration))
    bad=[row for row in rows if row[4]==0 or row[5]>=.166 or row[6] or row[7] or row[8]>.0001]
    if bad:raise ValueError(bad)
    print(f'{len(pairs)} matched sites, {len(rows)*3} plant/ceramic LOD pairs checked')


if __name__=='__main__':
    main()

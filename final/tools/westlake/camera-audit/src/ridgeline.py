#!/usr/bin/env python3
"""Sample the released terrain only. Does not touch the original DSM or photos."""
import argparse
from math import atan2, ceil, degrees, floor
from pathlib import Path
from struct import iter_unpack, unpack
from lotus import A, B, C, VIEWS, Lens, az, heading, perp, sub, write


def profile(vertices, triangles, eye, angle, radius=7500):
    u, v = heading(angle), perp(heading(angle))
    # Intersect each triangle with the vertical plane through the viewing ray.
    along = [(x-eye[0])*u[0]+(z-eye[1])*u[1] for x, y, z, _ in vertices]
    side = [(x-eye[0])*v[0]+(z-eye[1])*v[1] for x, y, z, _ in vertices]
    sampled = {}
    for i,j,k,_ in iter_unpack('<4I',triangles):
        a,b,c = side[i],side[j],side[k]
        if (a<0 and b<0 and c<0) or (a>0 and b>0 and c>0):
            continue
        hits=[]
        for p,q in ((i,j),(j,k),(k,i)):
            l,r=side[p],side[q]
            if l==0:
                hits.append((along[p],vertices[p][1]))
            if l*r<0:
                t=l/(l-r)
                depth=along[p]+t*(along[q]-along[p])
                height=vertices[p][1]+t*(vertices[q][1]-vertices[p][1])
                hits.append((depth,height))
        if len(hits)<2:
            continue
        d0,h0=min(hits)
        d1,h1=max(hits)
        if d1<=d0:
            continue
        first=max(350,10*ceil(d0/10))
        last=min(radius-10,10*floor(d1/10))
        for metres in range(first,last+1,10):
            y=h0+(metres-d0)*(h1-h0)/(d1-d0)
            sampled[metres]=max(y,sampled.get(metres,float('-inf')))
    return sorted(sampled.items())


def run(terrain, folder):
    with terrain.open('rb') as f:
        if f.read(8)!=b'WLXH2026':
            raise ValueError('unexpected terrain signature')
        n,total,roads=unpack('<3I',f.read(12))
        if not (0<n<=500000 and 0<total<=1000000 and 0<roads<=50000):
            raise ValueError('invalid terrain counts')
        vertices=list(iter_unpack('<4f',f.read(16*n)))
        faces=f.read(16*total)
        if len(vertices)!=n or len(faces)!=total*16:
            raise ValueError('truncated terrain')
    # Constant eye height isolates the effect of the heading and ground mesh.
    result=[]
    y=2.60
    e=Lens.view(*VIEWS['K1A1575']).pos
    f=Lens.view(*VIEWS['K1A1558']).pos
    for label,p,q in [('earlier_north',(-1723.944,-760.9471),(-1685.56,-904.17)),
                      ('E_to_A',e,A),('E_to_B',e,B),('F_to_B',f,B),('F_to_C',f,C)]:
        yaw=az(sub(q,p))
        data=profile(vertices,faces,p,yaw)
        highest,d,h=max((degrees(atan2(h-y,d)),d,h) for d,h in data)
        row=[label,*p,y,*q,yaw,highest,d,h,len(data)]
        result.append(row)
        print('%s %.5f deg, %.1f m, %d elevations'%(label,highest,d,len(data)))
    folder.mkdir(parents=True,exist_ok=True)
    write(folder/'lotus_ridges.csv',
          'direction,eye_x,eye_z,eye_y,target_x,target_z,yaw_deg,highest_deg,distance_m,elevation_m,samples',result)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('terrain',type=Path)
    parser.add_argument('folder',type=Path)
    args=parser.parse_args()
    run(args.terrain,args.folder)

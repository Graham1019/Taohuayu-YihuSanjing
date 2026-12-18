"""Check contact along each Leifeng copper roll in the actual WLM1 files.

Each straight section follows a ray on plan. Cut the triangulated pan at
that azimuth, then compare the heights at the *union* of the breakpoints
of the two polygonal curves. This includes in-between spans, where two
well-seated endpoints can still hide an air gap over a convex pan.
"""
import argparse
import csv
from math import pi,tan
from pathlib import Path
import struct
import zlib
import numpy as np

HEADER=struct.Struct('<4sIIII6f')
APOTHEM=tan(pi/8)


def read(wlm):
    raw=wlm.read_bytes()
    magic,stride,n,count,digest,*_=HEADER.unpack_from(raw)
    if magic!=b'WLM1' or zlib.crc32(raw[HEADER.size:])!=digest:
        raise ValueError(wlm)
    p=np.ndarray((n,3),'<f4',raw,HEADER.size,strides=(stride,4))
    tri=np.frombuffer(raw,'<u4',count,HEADER.size+n*stride).reshape(-1,3)
    return p.astype(np.float64),tri


def require(ok,*evidence):
    if not ok:
        raise ValueError(evidence)


def check(folder,level):
    i=level-1
    count=(47,39,37,35,33)[i]
    n=8 if i==4 else 6
    roof=(17.645,14.034,13.475,12.694,12.159)[i]
    top=(12.011-.023,9.404-.023,8.963-.023,8.572-.023,1.927)[i]
    eave=(55.24-49.85,65.523-61.49,72.86-68.933,79.88-76.041,86.874-82.88)[i]
    rise=8.676 if i==4 else 4.157 if i==0 else 1.568
    curl=(.926,.719,.705,.69,.706)[i]
    throat=(.464,.488,.492,.501,.418)[i]

    def local(p):
        x,y,z=p.T
        u=x/(APOTHEM*np.maximum(z,.001))
        t=(roof-z)/(roof-top)
        g=np.maximum(0,(np.abs(u)-.43)/.57)
        h=eave+rise*t*(throat+(1.-throat)*t)+curl*g*g*(.4+.6*g)*(1.-t)**2
        return u,t,y-h

    # Find the pan triangles in the structural layer. Validate all positions
    # against the nominal control grid, but use stored heights in the test.
    s,tri=read(folder/f'lf{level}-s.wlm')
    u,t,dh=local(s)
    pan=(abs(dh)<1e-5)&(abs(u*8-np.rint(u*8))<1e-5)&(abs(t*n-np.rint(t*n))<1e-5)
    pan&=(abs(u)<1.00001)&(t>-.00001)&(t<1.00001)
    faces=tri[pan[tri].all(axis=1)]
    require(len(faces)==n*32,level,'pan',len(faces))
    edges=np.unique(np.sort(np.vstack([faces[:,[k,(k+1)%3]] for k in range(3)])),axis=1)
    a,b=s[edges[:,0]],s[edges[:,1]]

    def section(u):
        left=a[:,0]-u*APOTHEM*a[:,2]
        right=b[:,0]-u*APOTHEM*b[:,2]
        selected=(left*right<=0)&(np.abs(right-left)>1e-9)
        f=(left[selected]/(left-right)[selected])[:,None]
        path=a[selected]*(1.-f)+b[selected]*f
        path=np.unique(path[:,[2,1]],axis=0)
        require(abs(path[0,0]-top)<1e-5 and abs(path[-1,0]-roof)<1e-5,level,u,'short pan')
        return path

    p,tri=read(folder/f'lf{level}-d.wlm')
    u,t,dh=local(p)
    centre=(u+1)*count/2-.5
    number=np.rint(centre)
    phase=centre-number
    valid=(t>=-1.e-5)&(t<=1.00001)&(dh>-.045)&(dh<.185)
    selected=np.min(np.abs(np.abs(phase[:,None])-np.array([0,.32,.32/np.sqrt(2)])),axis=1)<.0001
    interior=tri[(valid&selected)[tri].all(axis=1)&(np.ptp(number[tri],axis=1)==0)]
    inspect=np.zeros(len(p),bool)
    inspect[np.unique(interior)]=True
    edges,crowns=[],[]
    unseated=0
    for j in range(count):
        lengths=[]
        for offset in (-.32,0,.32):
            selected=inspect&(number==j)&(abs(phase-offset)<.0001)
            line=np.unique(p[selected][:,[2,1]],axis=0)
            lengths.append(len(line))
            require(len(line)>6 and abs(line[0,0]-top)<1e-5 and abs(line[-1,0]-roof)<1e-5,
                    level,j,offset,'short cap',len(line))
            pan=section(2*(j+offset+.5)/count-1)
            points=np.union1d(pan[:,0],line[:,0])
            gap=np.interp(points,*line.T)-np.interp(points,*pan.T)
            if offset:
                edges.extend(gap)
                unseated+=int(max(gap)>1e-5)
            else:
                crowns.extend(gap)
        require(len(set(lengths))==1,level,j,lengths)
    return dict(floor=level,rolls=count,edge_sections=2*count,unseated=unseated,
                checked_points=len(edges),max_edge_gap_mm=round(max(edges)*1e3,3),
                min_crown_height_mm=round(min(crowns)*1e3,3))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('input',type=Path,help='Directory with lf1-s.wlm through lf5-d.wlm')
    p.add_argument('report',type=Path)
    p.add_argument('--historical',action='store_true',help='Allow a nonconforming reference mesh to be measured')
    args=p.parse_args()
    rows=[check(args.input,i) for i in range(1,6)]
    with args.report.open('w',encoding='utf-8',newline='') as f:
        writer=csv.DictWriter(f,list(rows[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    if not args.historical:
        for row in rows:
            require(not row['unseated'] and row['min_crown_height_mm']>10.,row)


if __name__=='__main__':
    main()

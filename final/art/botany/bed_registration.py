"""Frozen Yudai camera test. Project the *unchanged* boundary, not fitted plant tips."""
from argparse import ArgumentParser
from pathlib import Path
import csv
import math
from statistics import median

# Coordinates on 1380 px wide working crops. Markers on the rail are geometric
# controls. The pale edge in 1595 and bridge centre at the water in 1603 can
# only be identified approximately. No attempt to solve a camera from them.
PHOTO={'N1603':(4640,6960,890,3570,3750,570,1380,209),
       'P1595':(5589,3735,3180,1940,2400,350,1380,201)}
LAND=[('arch_axis',-1347.49,0.,-578.986, (542,65,31),None),
      ('fence_e',-1399.264,.301,-678.687,(133,124,9),None),
      ('fence_return',-1416.452,.301,-680.181,(1178,144,9),None),
      ('north_float',-1408.799,.169,-686.258,(387,172,8),None),
      ('inner_w',-1415.114,.392,-656.92,None,None),
      ('inner_e',-1391.987,.487,-659.504,None,None),
      ('rear_tip',-1388.87,.318,-647.67,None,(434,116,32))]
def cross(a,b):
    return (a[1]*b[2]-b[1]*a[2],a[2]*b[0]-b[2]*a[0],a[0]*b[1]-b[0]*a[1])
def unit(a):
    return tuple(v/math.hypot(*a) for v in a)
def dot(a,b):
    return sum(u*v for u,v in zip(a,b))
def pose(src,key):
    row,=[r.split() for r in (src/'poses.txt').read_text().splitlines() if r.startswith(key+' ')]
    return tuple(map(float,row[1:]))
def project(view,point):
    w,h,x,y,z,dx,dy,dz,fov,*_=view
    rel=(point[0]-x,point[1]-y,point[2]-z)
    gaze=unit((dx,dy,dz))
    right=unit(cross(gaze,(0,1,0)));up=cross(right,gaze)
    focal=.5*h/math.tan(.5*math.radians(fov))
    depth=dot(rel,gaze)
    return (w*.5+focal*dot(rel,right)/depth,h*.5-focal*dot(rel,up)/depth,depth,math.hypot(*rel))
def main():
    cli=ArgumentParser(description=__doc__)
    cli.add_argument('prior',type=Path,help='bank_probe.py before replacement')
    cli.add_argument('current',type=Path,help='bank_probe.py with N1603 and P1595')
    cli.add_argument('out',type=Path)
    args=cli.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    with (args.out/'bed-rays.csv').open('w') as rays,(args.out/'bed-cover.csv').open('w') as cover:
        wr=csv.writer(rays,lineterminator='\n');wc=csv.writer(cover,lineterminator='\n')
        wr.writerow(['view','point','east_m','up_m','south_m','x_px','y_px','depth_m','range_m','photo_x_px','photo_y_px','reading_radius_px','dx_px','dy_px'])
        wc.writerow(['view','state','x0_px','x1_px_exclusive','active_columns','top_min','top_median','top_10pct','top_90pct','stem_px','spent_px','green_px','all_pond_px'])
        for key,(pw,ph,ox,oy,cw,ch,rw,rh) in PHOTO.items():
            view=pose(args.current,key)
            assert view==pose(args.prior,key)
            width,height=view[:2]
            for tag,x,y,z,n,p in LAND:
                sample=n if key=='N1603' else p
                u,v,depth,dist=project(view,(x,y,z))
                read=['']*5
                if sample:
                    x0=(ox+sample[0]*cw/rw)*width/pw
                    y0=(oy+sample[1]*ch/rh)*height/ph
                    err=sample[2]*cw/rw*width/pw
                    read=[round(m,1) for m in (x0,y0,err,u-x0,v-y0)]
                wr.writerow([key,tag,x,y,z,*[round(m,2)for m in (u,v,depth,dist)],*read])
            for state,src in [('prior',args.prior),('current',args.current)]:
                with (src/(key+'-columns.csv')).open() as f:
                    data=[tuple(map(int,row.values())) for row in csv.DictReader(f)]
                assert len(data)==width
                for j in range(3,10):
                    a,b=int(j*width/10),int((j+1)*width/10)
                    rows=[r for r in data[a:b] if r[2]]
                    if not rows:continue
                    t=sorted(row[1] for row in rows)
                    wc.writerow([key,state,a,b,len(t),t[0],median(t),t[len(t)//10],t[len(t)*9//10],
                                 *[sum(r[k] for r in rows)for k in (3,4,5,2)]])
if __name__=='__main__':main()

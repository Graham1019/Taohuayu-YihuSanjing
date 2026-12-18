"""Yudai bridge cheek registration. All points use original full-resolution pixels.

The two cameras are taken from the running program. No correction to camera
position, focal length, projection offset or bridge placement is fitted here.
The six sightlines through the three bays are measured a little above water.
"""
from pathlib import Path
from dataclasses import dataclass
import argparse
import csv
import json
import subprocess
from survey_routes import FINAL,bridges

# Layout: native width, height, hand-read y, x at each clear edge from left.
READ={
    'P1595':(5589,3735,2095,(2507,2604,2679,2830,2906,2997)),
    'N1603':(4640,6960,3681,(1976,2055,2268,2458,2664,2767)),
}
YS={'P1595':(2139,2022,1992,1981,1967,1950),
    'N1603':(3745,3535,3481,3458,3431,3406)}
POSTS={'P1595':(2626,2682,2737,2793,2850,2901),
       'N1603':(2051,2150,2247,2346,2444,2543)}
S=bridges()['yudai']


@dataclass(frozen=True)
class Structure:
    key:str
    half_pier:float
    abut_w:float
    abut_e:float
    lintel:float
    post:float=5.53
    rail:float=5.31
    center:float=4.887

    @property
    def jambs(self):
        p=3.386
        d=self.half_pier
        return self.abut_e,p+d,p-d,d-p,-p-d,-self.abut_w


B0=Structure('B0',.918,7.346,7.546,3.758)
TRIAL=Structure('trial',.598,8.045,8.045,3.588,5.628,5.286,4.863)


class Camera:
    def __init__(self,key):
        self.key=key
        v=json.loads((FINAL/'art/survey/cameras.json').read_text())['views'][key]
        width,height,self.row,self.read=READ[key]
        self.fx,self.fy=v['fx_px']*width/v['width'],v['fy_px']*height/v['height']
        self.cx,self.cy=v['cx_px']*width/v['width'],v['cy_px']*height/v['height']
        self.m=v['matrix_world']
        self.eye=tuple(r[3] for r in self.m[:3])

    def project(self,x,y,z):
        e,h,s=S.world(x,y,z)
        delta=[v-c for v,c in zip((e,-s,h),self.eye)]
        u,v,d=(sum(self.m[j][i]*delta[j] for j in range(3)) for i in range(3))
        assert d<0
        return (self.cx-self.fx*u/d,self.cy+self.fy*v/d)

    def ray(self,u,v,depth):
        """Convert an observed pixel at local across-axis distance to world XYZ."""
        r=((u-self.cx)/self.fx,(self.cy-v)/self.fy,-1.)
        de,dn,dh=(sum(row[i]*r[i] for i in range(3)) for row in self.m[:3])
        a,b=S.unit
        x,n,h=self.eye
        z=(S.center[0]-x)*b-(n+S.center[1])*a
        t=(depth-z)/(-b*de-a*dn)
        return (x+t*de,h+t*dh,-n-t*dn)

    def edges(self,obj):
        for i,x in enumerate(obj.jambs):
            # Pier edges near the centre or abutments at the sides bound each
            # hole. The exposed edge is the most restrictive of the two faces.
            xs=[self.project(x,1.0,z)[0] for z in (-4.718,4.718)]
            yield (min if i%2 else max)(xs)

    def samples(self,obj):
        values=list(self.edges(obj))
        for i,(ref,at) in enumerate(zip(self.read,values)):
            yield 'jamb.x.'+str(i),ref,at
        for i in range(3):
            j=2*i
            yield 'clear.w.'+str(i),self.read[j+1]-self.read[j],values[j+1]-values[j]
        for i,(name,y) in enumerate(zip(('water','soffit','slab','eye','cap','post'),
                  (0,obj.lintel,4.475,obj.center,obj.rail,obj.post))):
            z=-4.566
            if name=='soffit':z=4.7
            yield name+'.y',YS[self.key][i],self.project(0,y,z)[1]
        for i,ref in enumerate(POSTS[self.key]):
            yield 'post.x.'+str(i),ref,self.project(4.45-1.78*i,5.15,-4.566)[0]


def tabulate(path):
    with path.open('w',encoding='utf-8') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['camera','feature','read_px','B0_px','delta0_px','trial_px','delta_px'])
        for key in READ:
            c=Camera(key)
            for (name,r,a),(_,_,b) in zip(c.samples(B0),c.samples(TRIAL)):
                w.writerow([key,name,r,round(a,2),round(a-r,2),round(b,2),round(b-r,2)])


def trace(path,probe):
    """Find the first land *in plan*. Look up its height in the real terrain.

    This deliberately ignores the height along the diameter observation ray.
    A below-horizon ray can hit the lake first. Reproject the bank waterline
    instead of claiming the observed pixel looks at the shore.
    """
    samples=[]
    for key in READ:
        c=Camera(key)
        for bay in range(3):
            lo,hi=c.read[bay*2:bay*2+2]
            for ufrac in (.125,.5,.875):
                u=lo+(hi-lo)*ufrac
                for reach in range(5,2510):
                    x,y,z=c.ray(u,c.row,float(reach))
                    samples.append((key,bay,ufrac,reach,x,y,z))
    p=subprocess.run([str(probe),str(FINAL/'assets'),'--rays'],check=True,
        input='\n'.join(f'{s[-3]} {s[-1]}' for s in samples),text=True,stdout=subprocess.PIPE)
    hits=set()
    with path.open('w',encoding='utf-8') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['camera','bay','fraction','depth','x','z','ground','bank','path',
                    'water_y_px','top_y_px','top_m'])
        heights=p.stdout.strip().splitlines()
        assert len(heights)==len(samples)
        for sample,result in zip(samples,heights):
            key=sample[:3]
            if key in hits:continue
            h,b,d=map(float,result.split(','))
            if b<0:continue
            hits.add(key)
            x,y,z=sample[4:]
            c=Camera(sample[0])
            k=sample[1]
            z0=sample[3]
            a,t=S.unit
            u=a*(x-S.center[0])+t*(z-S.center[1])
            top=YS[sample[0]][1]+(46 if k!=1 else 3)
            lo,hi=c.read[k*2:k*2+2]
            above=c.ray(lo+(hi-lo)*sample[2],top,z0)[1]
            w.writerow([*sample[:4],round(x,3),round(z,3),h,b,d,
                        round(c.project(u,0,z0)[1],2),top,round(above,3)])
        assert len(hits)==18


if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('--out',type=Path,required=True)
    a.add_argument('--probe',type=Path)
    args=a.parse_args()
    tabulate(args.out/'yudai_edges.csv')
    if args.probe:trace(args.out/'yudai_land.csv',args.probe)

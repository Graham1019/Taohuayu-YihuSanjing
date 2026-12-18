"""Project survey observations with the camera *logged by the renderer*.
Coordinates in WL1 (east, up, south), measured from top left at pixel edges.
Optional run directory replaces the distributed station table.
"""
import argparse,csv
from pathlib import Path
from collections import defaultdict
import numpy as np
final=Path(__file__).resolve().parents[2]
survey=final/'art'/'survey'
def read(file):
    with Path(file).open(encoding='utf-8-sig') as f:return list(csv.DictReader(f))
def write(path,rows):
    path=Path(path)
    path.parent.mkdir(exist_ok=True,parents=True)
    with path.open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]))
        w.writeheader();w.writerows(rows)
def unit(v):return v/np.linalg.norm(v)
class Lens:
    def __init__(self,r):
        vec=lambda k:np.array([float(r[k+'_'+x]) for x in 'xyz'])
        self.eye=vec('eye')
        self.forward=unit(vec('dir'))
        self.right=unit(np.cross(self.forward,[0,1,0]))
        self.up=np.cross(self.right,self.forward)
        self.size=np.array([int(r['width']),int(r['height'])])
        self.focal=.5*self.size[1]/np.tan(np.radians(float(r['fov_y']))/2)
    def project(self,points,target=None):
        ray=np.array(points,dtype=float)-self.eye
        z=ray@self.forward
        xy=ray@np.stack([self.right,-self.up],axis=1)
        size=self.size if target is None else np.array(target)
        return (xy*(self.focal/np.expand_dims(z,-1))/self.size+.5)*size
    def ray(self,uv,size):
        x,y=(np.array(uv)/size-.5)*self.size/self.focal
        return unit(self.forward+x*self.right-y*self.up)
def points():
    anchors={r['id']:r for r in read(survey/'anchors.csv')}
    for r in read(final/'westlake'/'geo'/'atlas'/'PhotoFit.csv'):
        if r['photo']!='T08':continue
        a=anchors[r['anchor']]
        point=[float(a['east_m']),float(a['terrain_m']),-float(a['north_m'])]
        yield ('T08',r['anchor'],r['object'],'inferred',point,[800,488],
            [float(r['read_u']),float(r['read_v'])])
    for r in read(survey/'eaves.csv'):
        for frame in (['N1601'] if r['image']=='1601' else ['P1604','N1604']):
            yield (frame,r['id'],r['point'],r['certainty'],
                [float(r['world_'+k]) for k in 'xyz'],[int(r[k]) for k in ['width','height']],
                [float(r['u']),float(r['v'])])
def evaluate(files,changes=None):
    byid={}
    for f in files:
        src=f/'stations.csv' if f.is_dir() else f
        byid.update({r['frame']:Lens(r) for r in read(src)})
    out=[]
    for frame,name,part,confidence,p,size,uv in points():
        if frame not in byid:continue
        if changes and name in changes:p=changes[name]
        cam=byid[frame]
        xy=cam.project(p,size)
        dx,dy=xy-uv
        radius=np.linalg.norm([dx,dy])
        out.append(dict(frame=frame,key=name,part=part,confidence=confidence,
            usage='rejected-aspect' if frame=='N1604' else 'fit-only' if frame=='T08' else 'check',
            pixels_x=size[0],pixels_y=size[1],u=uv[0],v=uv[1],
            east=p[0],up=p[1],south=p[2],x=round(xy[0],3),y=round(xy[1],3),
            dx=round(dx,3),dy=round(dy,3),radial_px=round(radius,3),
            diagonal_pct=round(100*radius/np.linalg.norm(size),6)))
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('output',type=Path)
    p.add_argument('tables',type=Path,nargs='*')
    p.add_argument('--moved',type=Path,help='CSV of explicitly measured replacement key,east,up,south')
    a=p.parse_args()
    changes={x['key']:[float(x[k]) for k in ('east','up','south')] for x in read(a.moved)} if a.moved else {}
    data=evaluate(a.tables or [survey/'baseline.csv'],changes)
    if not data:raise ValueError('No station available')
    write(a.output,data)
    for r in data:
        if r['key'] in ('south','north','frontGable','rearGable','canopyLeft','canopyRight','crest'):
            print(r['frame'],r['key'],r['dx'],r['dy'],r['diagonal_pct'],r['usage'])

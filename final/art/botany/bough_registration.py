"""Kuahong vegetation, bridge and gable. Never move a world point to fit an eye.

All image observations are in full sensor/crop pixels. The yaw-only comparison
uses the KH-turn{1,4} eye and direction actually returned by OpenGL, then crops
the horizontal field symmetrically back to the dimensions of N1601 or P1604.
The geometric screen is independent of the full rendered bridge and its light.
"""
import argparse
from pathlib import Path
import sys
import math
import numpy as np
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'tools'/'studio'))
from register import Lens, points, read
from checks import report

def write(path,records):
    keys=list(records[0])
    report(path,' '.join(keys),([r[k] for k in keys] for r in records))

VIEWS={'N1601':'KH-turn1','P1604':'KH-turn4'}
# (left, top, width, height) of field crops at native resolution. The
# other two numbers are coordinates on the 920 px wide working proof.
ORIGIN={'N1601':(4936,1810,1968,790,369),'P1604':(2886,2370,1376,864,577)}
STEMS={'N1601':[(316,291,26),(320,244,15)],'P1604':[(631,470,33),(714,414,21)]}
def find_root(src,x,z):
    rows=[r for r in read(src/'garden.csv') if abs(float(r['x'])-x)<.013 and abs(float(r['z'])-z)<.013 and int(r['species']) in (33,34)]
    row,=rows
    return row,np.array([float(row[k]) for k in ('x','y','z')])

def compare(before,after,current,dest):
    _,seat=find_root(current,-1325.843,-851.448)
    lime,band=find_root(current,-1324.194,-853.006)
    band[1]+=float(lime['paint'])-2.
    results=[]
    byid={row['frame']:row for row in read(after/'stations.csv')}
    frozen={row['frame']:row for row in read(before/'stations.csv')}
    for frame,turn in VIEWS.items():
        width,height=[int(byid[frame][k]) for k in ('width','height')]
        left,top,cw,ch,h=ORIGIN[frame]
        records=[]
        for view,key,label,quality,pos,size,obs in points():
            if view==frame and key in ('frontGable','rearGable','highStack','lowStack','nearSpring','farSpring','crest'):
                records.append((key,quality,pos,obs,''))
                extent=size
        for k,(name,p) in enumerate((('boleFoot',seat),('coatTop',band))):
            x,y,rad=STEMS[frame][k]
            records.append((name,'C',p,[left+cw*x/920.,top+ch*y/h],round(rad*cw/920.,1)))
        for name in (frame,turn):
            for k in 'eye_x eye_z eye_y dir_x dir_y dir_z fov_y'.split():
                if frozen[name][k]!=byid[name][k]:raise ValueError('Moving camera '+name)
            if not all(byid[name][k]==byid[frame][k] for k in ('eye_x','eye_y','eye_z','fov_y')):
                raise ValueError('Yaw probe changed eye or vertical FOV')
            row={**byid[name],'width':width,'height':height}
            cam=Lens(row)
            orig=Lens(byid[frame])
            angle=math.atan2(cam.forward@orig.right,cam.forward@orig.forward)
            if name!=frame and (abs(angle-.062)>.00002 or abs(cam.forward[1]-orig.forward[1])>1e-6):
                raise ValueError('Expected a horizontal turn')
            crest=next(cam.project(x,extent)-uv for key,_,x,uv,_ in records if key=='crest')
            for key,grade,x,uv,uncertainty in records:
                xy=cam.project(x,extent)
                d=xy-uv
                results.append(dict(photo=frame,pose=name,yaw_rad=round(angle,7),point=key,certainty=grade,
                                sensor_w=extent[0],sensor_h=extent[1],east=round(x[0],5),up=round(x[1],5),south=round(x[2],5),
                                read_u=round(uv[0],2),read_v=round(uv[1],2),read_radius_px=uncertainty,
                                image_x=round(xy[0],2),image_y=round(xy[1],2),dx=round(d[0],2),dy=round(d[1],2),
                                rel_crest_dx=round(d[0]-crest[0],2),rel_crest_dy=round(d[1]-crest[1],2)))
    write(dest/'bough-rays.csv',results)

def screen(prior,current,dest):
    original,stump=find_root(prior,-1325.843,-851.448)
    updated,base=find_root(current,-1325.843,-851.448)
    if not np.array_equal(stump,base) or updated['turn']!=original['turn']:
        raise ValueError('Bole placement moved')
    result=[]
    for name in ('N1601','P1604','N1604','KH-turn1','KH-turn4','KH-alt1','KH-alt4'):
        for state,src in (('B0',prior),('B5',current)):
            rows=read(src/(name+'-screen.csv'))
            for start,end in ((-4,4),(-2,2)):
                for lo,hi in ((-2,1),(0,1)):
                    subset=[r for r in rows if start<=int(r['along_m'])<end and lo<=int(r['lo_m'])<hi]
                    def total(k):return sum(int(r[k]) for r in subset)
                    n=total('on_screen')
                    timber,leaf,other=[total(k) for k in ('bole','canopy','other')]
                    if total('trials')!=400*(end-start)*(hi-lo) or timber+leaf+other>n:
                        raise ValueError('Bad sampling domain '+name)
                    result.append(dict(frame=name,state=state,x0=start,x1=end,lower=lo,upper=hi,
                                trials=total('trials'),on_screen=n,wood=timber,leaf=leaf,other=other,
                                prostrate_pct=round((timber+leaf)*100/n,2) if n else '',
                                all_plants_pct=round((timber+leaf+other)*100/n,2) if n else ''))
    write(dest/'bough-screen.csv',result)

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ('prior','current','before','after','dest'):cli.add_argument(key,type=Path)
    a=cli.parse_args()
    compare(a.before,a.after,a.current,a.dest)
    screen(a.prior,a.current,a.dest)

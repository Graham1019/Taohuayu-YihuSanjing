"""O09 independent recovery views. The original retake plate stays unchanged."""
from math import sin,cos,atan,atan2,hypot,tan,degrees,radians
from pathlib import Path
import csv
import sys
import numpy as np

# Manual readings on the 740 × 430 source from the existing study.
# Last field is fit weight. The tree and marker are optional consistency checks.
CONTROLS=[
    ("gate top left",3.26,-9.70,11.4,309,281,.5),
    ("gate top right",-3.26,-9.70,11.4,412,281,.5),
    ("gate sill left",3.26,-9.70,6.54,309,344,1),
    ("gate sill right",-3.26,-9.70,6.54,412,344,1),
    ("crest",0,0,16.32,357,183,.4),
    ("upper left",4.16,-10.62,6.536,302,348,1),
    ("upper right",-4.16,-10.62,6.536,418,348,1),
    ("platform left",4.16,-15.15,5.437,292,375,1),
    ("platform right",-4.16,-15.15,5.437,428,375,1),
    ("lower left",4.774,-27.448,5.458,251,390,1),
    ("lower right",-4.774,-27.448,5.458,465,390,1),
    ("street left",4.774,-29.287,4.973,239,405,.85),
    ("street right",-4.774,-29.287,4.973,475,405,.85),
    ("lion left",5.427,-12.37,5.89,265,359,.7),
    ("lion right",-5.427,-12.37,5.89,451,359,.7),
    ("tree",-5.6,-25.9,4.8,522,425,1),
    ("marker",17.7,-18.42,5.273,43,364,.2),
]
U=np.array([.992,-.126]); U/=np.linalg.norm(U)
V=np.array([-U[1],U[0]])
AXES=np.stack((U,V)); ORIGIN=np.array([-70.55,1484.96])


def world(x,z,h):
    e,s=ORIGIN+[x,z]@AXES
    return (e,h,s)


def project(camera):
    x,z,h,az,pitch,f=camera
    P=np.array([row[1:4] for row in CONTROLS])-[x,z,h]
    u=P[:,0]*sin(az)+P[:,1]*cos(az)
    d=u*cos(pitch)+P[:,2]*sin(pitch)
    if np.any(d<=0):
        raise ValueError("point behind camera")
    px=370+f*(P[:,1]*sin(az)-P[:,0]*cos(az))/d
    py=215-f*(P[:,2]*cos(pitch)-u*sin(pitch))/d
    return np.stack((px,py),axis=1)


ref=np.array([r[4:6] for r in CONTROLS],float)
weights=np.sqrt(np.array([r[6] for r in CONTROLS]))[:,None]
def refine(start,lock=0):
    a=np.array(start,float)
    def residual(q):
        return ((project(q)-ref)*weights).ravel()
    for _ in range(25):
        r=residual(a)
        j=np.stack([(residual(a+step*1e-6)-r)*1e6 for step in np.eye(6)[lock:]],axis=1)
        dq=np.linalg.lstsq(j,r,rcond=None)[0]
        if np.linalg.norm(dq)<1e-9:
            break
        for attempt in range(12):
            b=a.copy()
            b[lock:]-=dq*(.5**attempt)
            t=residual(b)
            if t@t<r@r:
                a=b
                break
        else:
            break
    return a


def plate():
    # Keep the unchanged FramePlates.hpp O09 eye, target and FoV.
    x,z=AXES@(np.array([-78.623390198,1451.2384033])-ORIGIN)
    tx,tz=AXES@(np.array([-22.3524439274,1598.41736291])-ORIGIN)
    h=6.2399997711
    return (x,z,h,atan2(tx-x,tz-z),atan2(34.0237081978-h,hypot(tx-x,tz-z)),215/tan(radians(37.7903982233)*.5))


def slate(name,cam,light=(0,0),clay=False):
    x,z,h,az,pitch,f=cam
    q=[*world(x,z,h), *world(x+50*sin(az),z+50*cos(az),h+50*tan(pitch)), degrees(2*atan(215/f))]
    return (f"{name} @ 0 {light[0]} {light[1]} {int(clay)} 3.42 "+
            ' '.join(f"{i:.8f}" for i in q)+" haze 1.57 empty")


def main(dst):
    out=Path(dst)
    out.mkdir(exist_ok=True,parents=True)
    cams={'O09':plate(),'NP-free':refine([2,-57,7,-.06,.16,780])}
    # Ground samples from West's World.surface plus 1.57 m.
    # NP-free lets all six parameters float and is not a walking station.
    eyes={
        'NP-step':(.294,-43.71,5.6002531),
        'NP-path':(.294,-52.128,4.6510811),
        'NP-wide':(.294,-62.821,3.0738003),
        'NP-oblique':(-6.35,-43.71,5.6015139),
        'NP-bay':(1.712,-49.121,4.991374),
        'NP-east':(4.31,-43.71,5.6037855),
        'NP-track':(4.31,-52.128,4.6554012),
        'NP-axis':(.294,-49.121,4.9898815),
    }
    for name,(x,z,h) in eyes.items():
        cams[name]=refine([x,z,h,-.06,.16,780],3)
    frames=[]
    values=[]
    for name,cam in cams.items():
        p=project(cam)
        diff=np.linalg.norm(p-ref,axis=1)
        print(name,'eye',cam[:3],'vfov',degrees(2*atan(215/cam[5])),'door width',p[3,0]-p[2,0],
              'tree',p[-2],'rms',np.sqrt(np.mean(diff**2)))
        for item,(x,y),d in zip(CONTROLS,p,diff):
            values.append((name,*item,round(x,2),round(y,2),round(d,2)))
        if name=='O09':
            continue
        frames.extend([slate(name+'-day',cam),slate(name+'-clay',cam,clay=True)])
        if name in ('NP-path','NP-east'):
            frames.extend([slate(name+'-night',cam,(0,2)),slate(name+'-rain',cam,(1,2))])
    (out/'gate.txt').write_text('\n'.join(frames)+'\n',encoding='utf-8')
    with (out/'np-controls.csv').open('w',encoding='utf-8',newline='') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['station','landmark','u_m','v_m','h_m','ref_x','ref_y','weight','project_x','project_y','delta_px'])
        w.writerows(values)


if __name__=='__main__':
    main(sys.argv[1])

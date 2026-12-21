"""Test LOD on both approach and retreat at fixed wind, default 1080p.

At each nominal threshold and hysteresis limit two lens values only 0.02%
apart bound ordinary parallax. These are raw, separate GL framebuffers.
Run from the project root with the executable and an empty scratch path.
"""
import argparse
import math
from pathlib import Path
import re
import subprocess
import sys
import numpy as np
from PIL import Image

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
import retake

# Actual post-instance centres of the local spheres in QY, not the tree bases.
records=[
    ('dawn',(-1655.47998,15.02166176,-892.718018),1.619,(7.5,15.8,39,119),(.749,-.1,.654),(.1,3.47,.43)),
    ('frond',(-1653.232422,5.1472187,-890.621948),1.619,(2.8,5.4,14),(.91,-.097,.51),(0,0,0)),
    ('lee',(-1661.22998,13.137093,-911.77002),1.412,(7.5,15.8,39),(.927,.035,.088),(0,4.17,0)),
    ('laurel',(-1663.09998,9.351889,-903.672),1.264,(10.8,17.4,32),(-.294,.661,-.745),(1.,4.,-1.)),
    ('walk-crown',(-1661.68567,3.89251828,-892.130249),.686788,(32,60),(.91,.105,.643),(0,.24,0)),
    ('bed',(-1655.609985,.668,-892.788025),1.,(5.6,14,38),(.873,.292,.576),(.22,0,.43)),
    ('lee-bed',(-1661.359985,.668,-911.840027),1.,(5.6,14),(-.793,.259,.618),(-.113,0,.074)),
    # The three high points behind the roof, the separate silhouette
    # over the bridge and four trees crossed by the same moving shot.
    ('arch',(-1696.760986,12.892871,-903.77002),1.341,(7.5,15.8,39,119),(.45,.192,.899),(0,5.05,0)),
    ('ridge',(-1733.18604,12.655076,-908.25702),1.362,(7.5,15.8,39,119),(-.381,.197,.884),(0,4.64,0)),
    ('hollow',(-1728.5,11.58833,-907.5),1.197,(7.5,15.8,39,119),(-.244,.336,.945),(0,3.53,0)),
    ('brink',(-1726.22998,11.748635,-909),1.214,(7.5,15.8,39,119),(.472,.353,-.698),(0,4.05,0)),
    ('inner-spire',(-1713.38403,8.669703,-900.39148),.868993,(7.5,15.8,39),(.694,.426,.631),(0,3.42,0)),
    ('outer-spire',(-1774.62024,11.608269,-910.5863),1.193873,(7.5,15.8,39),(.761,.289,.542),(0,4.16,0)),
    ('inner-laurel',(-1715.75,7.773497,-898.75),1.031,(5.95,14.6,39),(.926,.188,.449),(0,1.28,0)),
    ('inner-shelter',(-1720.24,7.864861,-894.75),1.091,(5.95,14.6,39),(.651,.384,.774),(0,1.48,0)),
    ('inner-low',(-1728.14661,8.416318,-904.93268),.839062,(7.5,15.8,39),(.417,.18,.898),(0,2.61,0)),
    ('inner-crook',(-1724.25,9.937722,-899.75),1.014,(7.5,15.8,39,119),(.463,.292,.829),(0,2.39,0)),
    ('inner-bent',(-1727.5,9.898619,-894.25),1.044,(7.5,15.8,39,119),(-.619,.227,.748),(0,1.64,0)),
    # The two shared quay crowns retain distinct transform and growth.
    # Inlet-back and inlet-copper use the old grove's instance buffer
    # except in the short overlap between reductions.
    ('inlet-willow',(-1644.16174,6.098496,-855.81018),1.400741,(10.82,23.6,54.35,136),(.859,-.126,.43),(0,1.23,0)),
    ('inlet',(-1641.21118,7.619584,-846.68842),.963352,(42,69,103,210),(.931,-.039,.361),(0,2.57,0)),
    ('quay-split',(-1632.52893,9.101911,-833.07947),1.285014,(8,21,46,126),(.949,-.067,.318),(0,2.31,0)),
    ('quay-fan',(-1634.37854,8.744569,-827.729),1.223692,(8,21,46,126),(.972,-.051,.227),(0,2.04,0)),
    ('inlet-back',(-1739.09753,6.205611,-824.20752),.806355,(5.9,24,121,210),(.986,-.043,.115),(0,1.76,0)),
    ('inlet-copper',(-1721.08496,9.106192,-845.03339),.847413,(5.9,24,149,242),(.944,.103,.228),(0,2.39,0)),
    ('inlet-shadow',(-1802.08459,8.470287,-849.74011),1.167982,(5.9,24,121,210),(.977,-.036,.189),(0,2.85,0)),
    # A reverse glance from the water and a walk along the paving.
    ('ridge-soil',(-1733.31604,.668,-908.327026),1.,(5.6,14,38),(-.638,.36,-.709),(-.432,.01,-.61)),
    ('hollow-soil',(-1728.630005,.668,-907.570007),1.,(5.6,14,38),(-.85,.414,.427),(-.649,.42,.173)),
]

# Approach through each hand-shaped spray. Retain the original 'laurel'
# crossing on the opposite side, where the crown centre still wins.
patches={
    'laurel-tip': ('laurel', (-1663.09998,9.351889,-903.672),1.264,(-1661.3405,13.042769,-897.32111),1.567),
    'honey-tip': ('honey', (-1656.4659,4.790808,-895.43298),.695,(-1658.3018,7.390108,-895.08112),1.290),
}
for alias,(_,centre,size,tip,radius) in patches.items():
    towards=np.subtract(tip,centre)
    records.append((alias,centre,size,(10.8,17.4,32,119),towards,towards))

def stations(group,eco,height=1080):
    for name,p,scale,cuts,v,shift in records:
        if group and name not in group:continue
        for k,d in enumerate(cuts):
            reach=d*scale*(height/1080)/(1.36 if eco else 1.)
            if name in patches:
                # Both centres lie on the ray. At the outer crossing of
                # their union min(centreRange,2*clearance) equals reach.
                reach=max(reach,np.linalg.norm(v)+patches[name][-1]*scale+reach*.5)
            eye=np.array(p)+np.array(v)/np.linalg.norm(v)*reach
            aim=np.array(p)+np.array(shift)
            for j,t in enumerate((.91,.9999,1.0001,1.0389,1.0391,1.09,.9611,.9609)):
                key=f'{name}-{k}-{j}'
                fov=math.degrees(2*math.atan(.472*t))
                yield key,key+' @ 2 0 0 0 6.37 '+' '.join(f'{x:.9f}' for x in (*eye,*aim,fov))+' empty'

def shoot(a):
    out=a.out.resolve()
    out.mkdir(exist_ok=False,parents=True)
    width,height=a.height*16//9,a.height
    plan=list(stations(a.group,a.eco,height))
    slate=out/'sweep.txt'
    slate.write_text(''.join(x+'\n' for k,x in plan),encoding='utf8')
    cmd=[a.exe.resolve(),'--hidden','--silent','--no-vsync','--clean','--slate',slate,'--survey',out,
         '--width',str(width),'--height',str(height)]
    env=retake.viewer_env(WL_TRACE_DETAILS='1')
    with (out/'sweep.log').open('wb') as f:
        subprocess.run(cmd+(['--eco'] if a.eco else []),env=env,stdout=f,stderr=subprocess.STDOUT,check=True,cwd=out)
    raw=(out/'sweep.log').read_text(encoding='utf8')
    rows=retake.read(out/'stations.csv')
    if 'GL_errors=0' not in raw or [r['frame'] for r in rows]!=[k for k,x in plan]:raise ValueError('Invalid sweep')
    traces=re.findall('instance-detail qy[.](\\S+) pass=2 far=([.0-9]+) total=1 selected=([01]) submitted=([01]) triangles=([0-9]+)(?: exchange=([-+.e0-9]+))?',raw)
    offset=1+len(traces)
    order=[]
    for name,limit,*_ in traces:
        k=(name,limit)
        if k in order:
            offset=len(order)
            break
        order.append(k)
    if not offset or len(traces)%offset or len(traces)//offset<len(rows):raise ValueError('Misaligned trace')
    states={}
    for i,r in enumerate(rows):
        x=(i-len(rows))*offset
        slate=traces[x:][:offset]
        name=r['frame'].rsplit('-',2)[0]
        if name in patches:name=patches[name][0]
        states[r['frame']]=' '.join(f'{d}/{e or 0}' for g,d,sel,shown,tris,e in slate if g==name and int(shown))
        if [(g,d) for g,d,*_ in slate]!=order:raise ValueError('Invalid trace order')
    stats=[]
    for key,_ in plan[::8]:
        for step,label in ((1,'nominal'),(3,'retreat'),(6,'approach')):
            f=key[:-1]+str(step)
            g=key[:-1]+str(step+1)
            images=[]
            for j in (f,g):
                with Image.open(out/(j+'.ppm')) as im:
                    if im.size!=(width,height):raise ValueError(j)
                    images.append(np.asarray(im,dtype=np.int16))
            delta=np.abs(images[0]-images[1]).max(2)
            half=round(500*height/1080)
            roi=delta[height//6:height*5//6,width//2-half:width//2+half]
            stats.append(dict(pair=key[:-2],edge=label,first=states[f],second=states[g],
                              mean=round(float(roi.mean()),4),over24=int((roi>=24).sum()),
                              over60=int((roi>=60).sum()),whole24=int((delta>=24).sum()),
                              first_frame=f,second_frame=g))
    retake.save(out/'cuts.csv',stats)
    print(out,len(rows),'poses,',len(stats),'paired crossings')
    for s in sorted(stats,key=lambda m:m['over24'],reverse=True)[:8]:
        print(s['pair'],s['edge'],s['first'],s['second'],s['over24'])

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe',type=Path)
    ap.add_argument('out',type=Path)
    ap.add_argument('--group',nargs='+',choices=[r[0] for r in records])
    ap.add_argument('--height',type=int,default=1080,choices=[540,720,900,1080,1440])
    ap.add_argument('--eco',action='store_true')
    shoot(ap.parse_args())

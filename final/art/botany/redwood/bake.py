"""Bake the 4 by 4 premultiplied atlas and fit per-cell mesh outlines."""
import argparse
import json
from pathlib import Path
import subprocess,tempfile
import numpy as np
from PIL import Image

PITCH=512
STEPS=(.022,.974)
STATIONS=((.022,.203,.637,.974),(.022,.431,.974),STEPS)

def outside(width,y,lower,upper,choices):
    """Width required at lower if choices are made at upper."""
    t=(y-lower)/(upper-lower)
    keep=(t>=0)&(t<1.)
    t=t[keep,None]
    cover=(width[keep,None]-choices*t)/(1.-t)
    return np.maximum(.013,np.max(cover,axis=0,initial=.013))

def half_outline(x,y,levels):
    """Smallest area convex enclosure at fixed bending stations.

    Enumerate candidate inner widths. For a given interior envelope the two
    end bounds follow directly from linear interpolation. One texel padding
    keeps the base connected even when the normal tips over.
    """
    candidates=np.arange(.066,.497,.003)
    a,b=levels[:2]
    if len(levels)==2:
        foot=outside(x,y,a,b,candidates)
        cost=(foot+candidates)+np.where(foot>.497,np.inf,0.)
        m=int(np.argmin(cost))
        values=[foot[m],candidates[m]]
    elif len(levels)==3:
        c=levels[-1]
        foot=outside(x,y,a,b,candidates)
        tip=outside(x,y,c,b,candidates)
        cost=(foot+candidates)*(b-a)+(candidates+tip)*(c-b)
        m=int(np.argmin(np.where(np.maximum(foot,tip)>.497,np.inf,cost)))
        values=[foot[m],candidates[m],tip[m]]
    else:
        c,d=levels[2:]
        foot=outside(x,y,a,b,candidates)
        tip=outside(x,y,d,c,candidates)
        joint=outside(x,y,b,c,candidates)
        cost=(foot+candidates)*(b-a)+(candidates[:,None]+candidates)*(c-b)
        cost+=(candidates+tip)[:,None]*(d-c)
        valid=(candidates>=joint[:,None])&(foot<=.497)&(tip[:,None]<=.497)
        m,n=np.unravel_index(np.argmin(np.where(valid,cost,np.inf)),cost.shape)
        values=[foot[n],candidates[n],candidates[m],tip[m]]
    assert max(values)<.5
    return np.round(values,6)

def profile(ink,levels):
    y,x=np.where(ink[...,3]>0)
    lines=np.unique(y)
    left=np.full(PITCH,PITCH,dtype=int)
    right=np.zeros(PITCH,dtype=int)
    np.minimum.at(left,y,x)
    np.maximum.at(right,y,x)
    along=np.maximum(.022,(lines+.5)/PITCH)
    bounds=(.5-left[lines]/PITCH,(right[lines]+1)/PITCH-.5)
    shape=[]
    for half in bounds:
        width=half_outline(half+.006,along,levels)
        assert np.max(half-np.interp(along,levels,width))<0.
        shape.append(width)
    l,r=shape
    # Start with a horizontal foot and order the outer edges CCW.
    pairs=[(.5-l[0],levels[0])]+list(zip(.5+r,levels))+list(zip(.5-l[:0:-1],levels[:0:-1]))
    return [[round(float(s),6),t] for s,t in pairs]

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('input',type=Path,help='plates.bin from plates.py')
    parser.add_argument('folder',type=Path)
    args=parser.parse_args()
    folder=args.folder.resolve()
    folder.mkdir(parents=True,exist_ok=True)
    for name in ('feather.png','vanes.png','profiles.json'):
        if (folder/name).exists():raise FileExistsError(folder/name)
    with tempfile.TemporaryDirectory() as tmp:
        project=Path(tmp)/'project'
        raw=Path(tmp)/'plates.raw'
        subprocess.run(['c++','-std=c++17','-O3',str(Path(__file__).with_name('project.cpp')),
                        '-o',str(project)],check=True)
        normal=Path(tmp)/'vanes.raw'
        values=subprocess.check_output([str(project),str(args.input),str(raw),str(normal)],text=True)
        data=np.fromfile(normal,dtype=np.uint8).reshape(4,4,256,256,4)
        ink=data.transpose(0,2,1,3,4).reshape(1024,1024,4)
        assert (ink[:,:,:3]<=ink[:,:,3:]).all()
        Image.fromarray(ink[::-1]).save(folder/'vanes.png')
        metrics=np.asarray([[float(v) for v in line.split()] for line in values.splitlines()])
        cells=np.fromfile(raw,dtype=np.uint8).reshape(16,PITCH,PITCH,4)
    sheet=np.zeros((PITCH*4,PITCH*4,4),dtype=np.uint8)
    entries=[]
    for slot,src in enumerate(cells):
        outline=[profile(src,levels) for levels in STATIONS]
        alpha=src[...,3]
        assert np.all(src[...,:3]<=alpha[...,None])
        assert not (np.any(alpha[:10]) or np.any(alpha[-10:]) or np.any(alpha[:,:10]) or np.any(alpha[:,-10:]))
        assert alpha[12,256]>128
        cover=round(float(np.mean(alpha>=.479*255)),5)
        print(slot,'coverage',cover,'foot',outline[0][0:2])
        entry=dict(slot=slot,size=metrics[slot].tolist(),profiles=outline)
        entries.append(entry)
        i,j=slot%4,slot//4
        sheet[j*PITCH:(j+1)*PITCH,i*PITCH:(i+1)*PITCH]=src
    Image.fromarray(sheet[::-1]).save(folder/'feather.png')
    (folder/'profiles.json').write_text(json.dumps(entries,indent=1)+'\n')
    print('average coverage',round(float(np.mean(sheet[...,3]>=.479*255)),5))

if __name__=='__main__':main()

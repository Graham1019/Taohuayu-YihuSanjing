"""Measure the sampled outer arcs of 39 hall and 50 wall discs in captured views."""
from pathlib import Path
from math import pi
import csv,sys,argparse,json
import numpy as np
ART=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ART),str(ART/'yinxun')]
from verify import load,require
import registration as reg

def cameras(paths):
    for path in paths:
        for row in csv.DictReader(open(path,encoding='utf-8-sig')):
            x,h,z=[float(row['eye_'+a]) for a in 'xyz']
            u,v,w=[float(row['dir_'+a]) for a in 'xyz']
            eye=np.array(reg.local((x,-z,h),reg.TERRACE_ANGLE,reg.TERRACE))
            d=np.array(reg.local((reg.CENTRE[0]+u,reg.CENTRE[1]-w,v),reg.TERRACE_ANGLE,0.))
            d/=np.linalg.norm(d)
            right=np.cross(d,[0.,0.,1.])
            right/=np.linalg.norm(right)
            frame=np.column_stack((right,np.cross(right,d),d))
            half=np.array([float(row['width']),float(row['height'])])*.5
            f=half[1]/np.tan(np.deg2rad(float(row['fov_y'])*.5))
            yield row['frame'],eye,frame,half,f

def arcs(root,tea):
    names={'南檐 · 筒瓦当 · M','南檐东段 · 筒瓦当 · M'} if tea else {'粉墙 · 勾头 · D'}
    q,meta=load(root,'quay-m' if tea else 'quay-d')
    start=0
    parts=[]
    for o in meta['objects']:
        stop=start+o['triangles']
        if o['name'] in names:parts.append(q[start:stop,:,:3])
        start=stop
    require(len(parts)==len(names),'Missing seal group')
    p=np.unique(np.concatenate(parts).reshape(-1,3),axis=0).astype(float)
    index=np.rint((p[:,0]-12.159)/.2403).astype(int)+19 if tea else (
        np.rint((p[:,0]-3.031)/(5.3/24.)).astype(int)*2+(p[:,1]>1.717))
    strips=[]
    counts=[]
    for i in range(39 if tea else 50):
        mesh=p[index==i]
        axis=np.array([0.,-1.,.032]) if tea else np.array([0.,-1.+2*(i%2),0.])
        axis/=np.linalg.norm(axis)
        # The centreline from the common spindle is independent of the
        # number of spans. Select the ring of maximum radius at this level.
        centre=mesh.mean(0)
        delta=mesh-centre
        radii=np.linalg.norm(delta-(delta@axis)[:,None]*axis,axis=1)
        ring=mesh[abs(radii-radii.max())<.000025]
        c=ring.mean(0)
        x=np.array([1.,0.,0.]); up=np.cross(axis,x)
        n=len(ring)
        a=np.arctan2((ring-c)@up,(ring-c)@x)
        require(n>=16 and n<64 and np.max(abs(np.diff(np.sort(a))-2.*pi/n))<.0001,'Disc profile')
        theta=np.sort(a)[:,None]+(2.*pi/n)*np.linspace(0.,1.,9)[None,:]
        strips.append(c+radii.max()*(np.cos(theta)[:,:,None]*x+np.sin(theta)[:,:,None]*up))
        counts.append(n)
    return np.concatenate(strips),counts

def main(paths,root):
    shots=list(cameras(paths))
    results={}
    for tea in (True,False):
        strips,counts=arcs(root,tea)
        count=sum(counts)
        maximum=0.;frame=None
        for name,eye,matrix,half,f in shots:
            eye_space=(strips-eye)@matrix
            keep=(eye_space[:,:,2].min(axis=1)>.11)
            if not keep.any():continue
            p=eye_space[keep]
            screen=half+p[:,:,:2]*[f,-f]/p[:,:,2:]
            inside=((screen>=0.)&(screen<2.*half)).all(2)
            if not inside.any():continue
            a,b=screen[:,0],screen[:,-1]
            d=b-a
            along=np.clip(((screen-a[:,None,:])*d[:,None,:]).sum(2)/np.maximum((d*d).sum(1)[:,None],1e-12),0.,1.)
            gap=np.linalg.norm(screen-a[:,None,:]-d[:,None,:]*along[:,:,None],axis=2)
            rate=gap[inside].max()
            if rate>maximum:maximum=rate;frame=name
        label='hall' if tea else 'wall'
        results[label]=dict(outlines=len(counts),spans=[min(counts),max(counts)],
            edges=count,cameras=len(shots),worst_frame=frame,error_px=round(float(maximum),4))
    return results

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('wlx',type=Path)
    p.add_argument('stations',type=Path,nargs='+')
    args=p.parse_args()
    print(json.dumps(main(args.stations,args.wlx),indent=2))

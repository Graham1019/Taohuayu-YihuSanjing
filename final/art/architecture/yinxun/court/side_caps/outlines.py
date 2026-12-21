"""Project maximum-radius and front rings through recorded side cameras."""
from pathlib import Path
import sys,json,numpy as np
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART/'yinxun/court'),str(ART)]
from outline import cameras
from verify_court import read
from guard import PARTS,SPANS,require,names,local,PITCH

def strips(mesh,sign,front):
    t=np.array([0.,sign,0.])
    axis=np.array([sign,0.,.032])/np.hypot(1.,.032)
    up=np.cross(axis,t)
    arcs=[]
    for i in range(-13,14):
        select=abs(local(mesh,sign)[:,:,0].mean(1)-i*PITCH)<.1
        pts=np.unique(mesh[select,:,:3].reshape(-1,3),axis=0).astype(float)
        offsets=pts-pts.mean(0)
        r=np.linalg.norm(offsets-(offsets@axis)[:,None]*axis,axis=1)
        axial=offsets@axis
        q=axial if front else r
        ring=pts[q>q.max()-.000004]
        n=len(ring)
        c=ring.mean(0)
        radius=np.linalg.norm(ring-c,axis=1).mean()
        theta=np.sort(np.arctan2((ring-c)@up,(ring-c)@t))
        require(n==SPANS[i+13] and abs(np.diff(theta)-2.*np.pi/n).max()<.00007,'Changed ring')
        phi=theta[:,None]+(2.*np.pi/n)*np.linspace(0.,1.,9)[None,:]
        arcs.append(c+radius*(np.cos(phi)[:,:,None]*t+np.sin(phi)[:,:,None]*up))
    return np.concatenate(arcs)
def measure(arrays,shots):
    results={}
    for side,sign,part in PARTS:
        for front in (False,True):
            arcs=strips(arrays[names(side)[1]],sign,front)
            worst,frame,lane=0.,None,None
            indices=np.repeat(np.arange(-13,14),SPANS)
            for name,eye,matrix,half,f in shots:
                v=(arcs-eye)@matrix
                keep=v[:,:,2].min(1)>.11
                if not keep.any():continue
                v=v[keep]
                screen=half+v[:,:,:2]*[f,-f]/v[:,:,2:]
                inside=((screen>=0.)&(screen<2.*half)).all(2)
                if not inside.any():continue
                a=screen[:,0]
                delta=screen[:,-1]-a
                shift=screen-a[:,None,:]
                frac=np.clip((shift*delta[:,None,:]).sum(2)/np.maximum((delta*delta).sum(1)[:,None],1.e-12),0.,1.)
                gap=np.linalg.norm(shift-delta[:,None,:]*frac[:,:,None],axis=2)
                error=np.where(inside,gap,0.).max(1)
                best=error.argmax()
                if error[best]>worst:
                    worst=float(error[best])
                    frame=name
                    lane=int(indices[keep][best])
            results[side+('_front' if front else '_outer')]=dict(
                frames=len(shots),worst_frame=frame,lane=lane,maximum_px=round(worst,6))
    return results
if __name__=='__main__':
    arrays,_,_=read(Path(sys.argv[1]),'quay')
    shots=list(cameras(list(map(Path,sys.argv[2:]))))
    print(json.dumps(measure(arrays,shots),ensure_ascii=False,indent=2))

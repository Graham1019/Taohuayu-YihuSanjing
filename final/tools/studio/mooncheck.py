"""Intersection tests on the delivered, indexed runtime triangles, before vertex animation."""
from pathlib import Path
import sys,struct,zlib,json
from math import pi,cos,sin,tau,radians
import numpy as np
from cook import format_v1

def mesh(path):
    data=path.read_bytes()
    magic,stride,n,k,crc,*bounds=struct.unpack('<4sIIII6f',data[:44])
    assert magic==b'WLM1' and stride==40 and len(data)==44+n*40+k*4
    assert crc==zlib.crc32(data[44:])
    ids=np.frombuffer(data,'<u4',count=k,offset=44+40*n).reshape(-1,3)
    v=np.frombuffer(data,format_v1,count=n,offset=44)
    assert ids.max()<n
    points=v['p'][ids].astype('d')
    return points,v['part'][ids[:,0]]

def block(data):
    raw,tag=data
    origin=raw[:,0]
    A,B=(raw[:,1:]-raw[:,:1]).transpose(1,0,2)
    dot=lambda a,b:np.sum(a*b,axis=1)
    def ray(eye,path):
        q=eye-origin
        p=np.cross(path,B)
        det=dot(p,A)
        t=np.cross(q,A)
        safe=np.where(abs(det)>1.e-12,det,1.)
        u=dot(p,q)/safe;v=dot(t,path)/safe;s=dot(t,B)/safe
        hit=np.where((abs(det)>1.e-12)&(u>=-1.e-8)&(v>=-1.e-8)&(u+v<=1.00000001)&(s>0)&(s<1))[0]
        return [(float(s[i]),float(tag[i])) for i in hit[np.argsort(s[hit])]]
    return ray

def main(src):
    stone=mesh(src/'moon-s.wlm')
    x=stone[0]
    assert abs(x[:,:,1].max()-2.32)<1.e-5
    water=x[(x[:,:,1]<.1)&(np.linalg.norm(x[:,:,[0,2]],axis=2)>.55)]
    assert .002<water[:,1].max()<.019
    wall,wick=block(stone),block(mesh(src/'moon-m.wlm'))
    summary=dict(depth=float(x[:,:,1].min()),top=float(x[:,:,1].max()),ledge=float(water[:,1].max()),
        open_bores=0,blocked_shoulders=0,ports_with_flame=0,off_axis_blocked=0,upper_transits=0,upper_piers=0)
    for k in range(5):
        a=tau*k/5;d=np.array([sin(a),0,cos(a)])
        side=np.array([d[2],0,-d[0]]);centre=np.array([0.,.833,0.])
        for shift in (-.080,0.,.080):
            start=centre+side*shift
            assert not wall(start,d*1.28)
            summary['open_bores']+=1
        for sign in [-1,1]:
            assert wall(centre+side*sign*.097,d*1.28)
            summary['blocked_shoulders']+=1
            t=sign*radians(16)
            assert wall(centre,1.28*(d*cos(t)+side*sin(t)))
            summary['off_axis_blocked']+=1
        assert wick(centre+d*1.4,-d*1.45)[0][1]==246.
        summary['ports_with_flame']+=1
    for j in range(6):
        a=tau*j/6
        for shift in (0.,pi/6):
            d=np.array([sin(a+shift),0.,cos(a+shift)])
            hit=wall(d+[0.,1.476,0.],-d*2)
            if shift:
                assert hit
                summary['upper_piers']+=1
            else:
                assert not hit
                summary['upper_transits']+=1
    print(json.dumps(summary,indent=2))

if __name__=='__main__':
    main(Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]/'assets/studio/lakeside')

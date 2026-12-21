"""Projected area of all willow cards, before alpha testing and depth occlusion.
Approximates the mild-weather vertex deformation of this one fixed willow.
The count excludes ground, wood, solid leaves, reflected views and shadow maps.
"""
import csv,sys
from pathlib import Path
from math import cos,sin,pi,tan
import numpy as np
from check import triangles,PHASE
ORIGIN=np.array((-1644.161743,.9017458558,-855.8101807))
YAW=.245
SIZE=1.40074122
TINT=.584
CAM={}

def sm(a,b,v):
 q=np.clip((v-a)/(b-a),0.,1.)
 return q*q*(3.-2.*q)
def bend(v,seconds=6.37,uv=None,kind=None,part=None):
 x,y,z=v[:,0],v[:,1],v[:,2]
 r=np.stack([x*cos(YAW)-z*sin(YAW),y,x*sin(YAW)+z*cos(YAW)],axis=1)
 p=r*SIZE+ORIGIN
 h=y[:,None];q=PHASE*2.*pi
 p[:,[0,2]]+=sm(.21,6.51,h)*SIZE*(np.array([2*PHASE-1,2*TINT-1])*.37+np.array([.182,.123])*np.sin(q+.91*h))
 x,z=p[:,0,None],p[:,2,None]
 gust=np.sin(.31*x+.22*z+seconds*1.43+q);wave=np.sin(-.16*x+.53*z+seconds*2.21-1.7*q)
 air=np.array([.91,.42])*1.28*(.84+.163*wave)+np.array([.42,.31])*(gust+.36*wave)
 drape=sm(.72,2.95,np.linalg.norm(r[:,[0,2]],axis=1,keepdims=True))*sm(.02,.92,h)
 p[:,[0,2]]+=.049*air*np.maximum(sm(.41,9.1,h),.639*drape)*1.3
 if uv is not None:
    tip=np.where(kind==43,uv[:,0],(uv[:,1]*4.)%1.)*(kind!=32)
    flutter=np.sin(3.15*seconds+1.16*p[:,0]+1.93*p[:,2]+13.*part+q)
    p[:,[0,2]]+=air*(tip*tip*.053*(.36+.35*flutter))[:,None]
    p[:,1]+=tip*tip*flutter*(.007+.0027*1.28)
 return p

def wp(f,v):
 r=CAM[f]
 p=bend(v['p'].astype('f8'),float(r['sim_s']),v['st'],v['kind'],v['part'])
 eye=np.array([float(r['eye_'+t])for t in 'xyz'])
 front=np.array([float(r['dir_'+t])for t in 'xyz'])
 F=lambda z:z/np.linalg.norm(z)
 right=F(np.cross(front,[0,1,0]));up=F(np.cross(right,front))
 rel=p-eye;x,y,z=[rel@t for t in (right,up,front)]
 h=float(r['height']);w=float(r['width']);focal=h*.5/tan(float(r['fov_y'])*pi/360.)
 return np.column_stack([w*.5+x*focal/z,h*.5-y*focal/z,z])

def area(f,tag):
 v,_=triangles(tag.read_bytes())
 season=sum(float(CAM[f][key])*q for key,q in zip(('spring','summer','autumn','winter'),(.72,.992,.027,0.)))
 a=v[(v[:,0]['kind']==36)&(((v[:,0]['part']+.779*PHASE)%1.)<season)]
 p=wp(f,a.ravel()).reshape(-1,3,3)
 # Reconstruct homogeneous pixels for clipping at the eye plane.
 p[:,:,:2]*=p[:,:,2:]
 face=np.array([[1.,0.,0.],[-1.,0.,float(CAM[f]['width'])],[0.,1.,0.],[0.,-1.,float(CAM[f]['height'])],[0.,0.,1.]])
 off=np.asarray([0.,0.,0.,0.,float(CAM[f]['near'])])
 inside= p@face.T >= off
 outside=np.any(~np.any(inside,axis=1),axis=1)
 full=np.all(inside,axis=(1,2))
 work=p[full,:,:2]/p[full,:,2:]
 v0=work[:,1]-work[:,0];v1=work[:,2]-work[:,0]
 result=(abs(v0[:,0]*v1[:,1]-v0[:,1]*v1[:,0])).sum()/2.
 for tri in p[(~full)&(~outside)]:
    pieces=list(tri)
    for normal,k in zip(face,off):
        if not pieces:break
        prev=pieces[-1];dp=prev@normal-k;t=[]
        for now in pieces:
            dn=now@normal-k
            if (dp<0.)!=(dn<0.):t.append(prev+(now-prev)*(dp/(dp-dn)))
            if dn>=0.:t.append(now)
            dp=dn;prev=now
        pieces=t
    if len(pieces)<3: continue
    pts=np.asarray(pieces)
    x,y=(pts[:,:2]/pts[:,2:]).T
    result+=.5*abs(x@np.roll(y,1)-y@np.roll(x,1))
 return result

if __name__=='__main__':
    file=Path(sys.argv[1])
    old=Path(sys.argv[2])/'botany/salix-0.wlm'
    new=Path(sys.argv[3])/'botany/qy-drape-0.wlm'
    with file.open(encoding='utf-8-sig') as stream:
        for row in csv.DictReader(stream):
            f=row['frame']
            if not (f.startswith('curtain') or f=='inlet-walk'):continue
            CAM[f]=row
            print(f,round(area(f,old)),round(area(f,new)))

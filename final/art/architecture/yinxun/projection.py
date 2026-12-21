"""Test near hardware against measured camera rows from an actual walk.

Usage: python3 -B projection.py WLX_ROOT DETAIL/stations.csv OPEN/stations.csv ...
For the 27 semicircular courses, add --tiles before WLX_ROOT.
Rows include the direction, camera position, vertical FOV and rendered size.
The tolerance concerns longitudinal arcs and fixing rims at these cameras.
"""
import csv
import json
from pathlib import Path
import sys
import numpy as np

from verify import load,require,roll_rows
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from registration import CENTRE,local

X,Y,Z=np.eye(3)
SUB=16


def unit(p):
    return p/np.linalg.norm(p,axis=-1,keepdims=True)


def cameras(paths):
    for path in paths:
        with path.open(encoding='utf-8-sig') as f:
            for r in csv.DictReader(f):
                eye=np.array(local((float(r['eye_x']),-float(r['eye_z']),float(r['eye_y']))))
                direction=unit(local((CENTRE[0]+float(r['dir_x']),CENTRE[1]-float(r['dir_z']),
                                      float(r['dir_y'])),height=0.))
                right=unit(np.cross(direction,Z))
                matrix=np.stack((right,np.cross(right,direction),direction)).T
                half=np.array([float(r['width']),float(r['height'])])*.5
                focal=half[1]/np.tan(np.deg2rad(.5*float(r['fov_y'])))
                yield path.parent.name+'/'+r['frame'],eye,matrix,focal,half,float(r['near'])


def loops(y,eye,n):
    up=Z if eye else unit(Z+.107*X)
    right=X if eye else Y
    a,b,g,sides=(.0089,.0089,.0027,10) if eye else (.0168,.028,.0035,12)
    pivot=np.array([2.921,y,1.238])
    center=pivot if eye else pivot-.0027*Z-.028*up
    theta=np.arange(n*SUB)[:,None]*2*np.pi/(n*SUB)
    s,c=np.sin(theta),np.cos(theta)
    axis=np.cross(right,up)
    perp=unit(s*b*right+c*a*up)
    curve=center+s*a*right+c*b*up
    v=np.arange(sides)[:,None]*2*np.pi/sides
    return curve[:,None,:]+g*(perp[:,None,:]*np.cos(v)+axis*np.sin(v))


def circles(points,n,axis):
    # Project each turned row around its own centre. Rows are identified by
    # depth along the axis. Retain the first radius of every measured band.
    rows=points[np.argsort(points@axis)].reshape(-1,n,3)
    centres=rows.mean(axis=1)
    radii=rows[:,0,:]-centres
    t=np.arange(n*SUB)[:,None,None]*2*np.pi/(n*SUB)
    return centres+radii*np.cos(t)+np.cross(axis,radii)*np.sin(t)


def deviation(camera,ideal,vertices):
    name,eye,matrix,focal,half,near=camera
    def project(points):
        p=(points-eye)@matrix
        return p[...,:2]*focal/p[...,2,None]
    if np.min((vertices-eye)@matrix[:,2])<near:
        return 0.
    corners=project(vertices)
    if np.any((corners.min(axis=(0,1))>half)|(corners.max(axis=(0,1))< -half)):
        return 0.
    start=corners[:,None]
    edge=np.roll(start,-1,axis=0)-start
    delta=project(ideal).reshape(len(start),SUB,-1,2)-start
    frac=(delta*edge).sum(axis=-1)/np.maximum((edge**2).sum(axis=-1),1.e-14)
    return float(np.linalg.norm(delta-edge*np.clip(frac,0,1)[...,None],axis=-1).max())


def inspect(root,views):
    objects={}
    for key in ('qy-d','qy-f'):
        a,meta=load(root,key)
        start=0
        for ob in meta['objects']:
            end=start+ob['triangles']
            objects[ob['name']]=a[start:end]
            start=end
    def members(name,part):
        p=objects['东次间 · '+name]
        return p[p[:,0,12]==part]
    results={}
    def check(label,points,n,ideal):
        actual=points.reshape(-1,3).astype(float)
        reference=ideal[::SUB].reshape(-1,3)
        require(len(actual)==len(reference),'Bad sampling')
        dist=np.linalg.norm(reference[:,None]-actual,axis=2)
        match=dist.argmin(axis=1)
        require(len(np.unique(match))==len(match) and dist.min(axis=1).max()<.000002,
                'Profile changed at '+label)
        vertices=actual[match].reshape(n,-1,3)
        peak,shot=max((deviation(cam,ideal,vertices),cam[0]) for cam in views)
        require(peak>0.,'No view of '+label)
        results[label]=dict(segments=n,maximum_px=round(peak,5),frame=shot)
    def points(a):
        return np.unique(a[:,:,:3].reshape(-1,3),axis=0).astype(float)
    for side in (-1,1):
        y=-2.3132465+side*.0282
        for k,part,number in (('eye',515,10),('drop',517,12)):
            a=members('格扇 · 穿环 · D',part)
            p=points(a[abs(a[:,0,1]-y)<.022])
            n=len(p)//number
            check(k+str(side),p,n,loops(y,part==515,n))
        for z in (1.166,1.267):
            a=members('格扇 · 附件 · F',515)
            p=points(a[(abs(a[:,0,1]-y)<.006)&(abs(a[:,0,2]-z)<.006)])
            n=len(p)//4
            check(f'rivet{side}/{z}',p,n,circles(p,n,X))
        a=members('通间 · 折门直执手 · F',515)
        p=points(a[(a[:,0,1]<0)&(abs(a[:,0,2]-.948-side*.048)<.013)])
        n=len(p)//8
        axis=np.array([np.cos(1.448),np.sin(1.448),0.])
        check('socket'+str(side),p,n,circles(p,n,axis))
    return results


def roof_projection(root,views):
    """Compare the measured chords with arcs through the eight retained spans."""
    data,meta=load(root,'qy-d')
    offset=0
    for ob in meta['objects']:
        if ob['name']=='东次间 · 下檐 · 筒瓦 · D':
            lanes=list(roll_rows(data[offset:offset+ob['triangles']]))
            break
        offset+=ob['triangles']
    else:
        raise ValueError('No sampled east course')
    results={}
    # The crown and the two eaves define the semicircle on each section.
    # Subtract its chord to retain deviations in the swept roof underneath.
    for j in range(len(lanes[0])):
        p=np.array([lane[j][:,:3] for lane in lanes])
        n=p.shape[1]-1
        old=p[:,::n//8]
        a=(old[:,8:9]-old[:,:1])*.5
        b=old[:,4:5]-(old[:,8:9]+old[:,:1])*.5
        def arc(t):
            return b*np.sin(t*np.pi/8.)-a*np.cos(t*np.pi/8.)
        index=np.arange(n*SUB+1)*8./(n*SUB)
        residual=old-arc(np.arange(9)[:,None])
        i=np.minimum(7,index.astype(int))
        ideal=arc(index[:,None])+residual[:,i]+(index-i)[:,None]*(residual[:,i+1]-residual[:,i])
        require(np.max(np.linalg.norm(ideal[:,::SUB]-p,axis=-1))<.000002,'Roll shape changed')
        for name,eye,matrix,focal,half,near in views:
            depth=(p-eye)@matrix
            if np.max(depth[...,2])<near:
                continue
            uv=depth[...,:2]*focal/depth[...,2,None]
            middle=.5*(uv[:,1:]+uv[:,:-1])
            visible=(np.minimum(depth[:,1:,2],depth[:,:-1,2])>near)&np.all(abs(middle)<half,axis=-1)
            if not visible.any():
                continue
            q=(ideal[:,:-1].reshape(27,n,SUB,3)[visible]-eye)@matrix
            edge=(uv[:,1:]-uv[:,:-1])[visible][:,None]
            delta=q[...,:2]*focal/q[...,2,None]-uv[:,:-1][visible][:,None]
            fraction=(delta*edge).sum(axis=-1)/np.maximum((edge**2).sum(axis=-1),1.e-14)
            distance=np.linalg.norm(delta-edge*np.clip(fraction,0.,1.)[...,None],axis=-1).max()
            if distance>results.get(name,{}).get('maximum_px',-1.):
                results[name]=dict(maximum_px=round(float(distance),5),section=j,spans=n)
    require(bool(results),'No view of the east roof')
    return results


if __name__=='__main__':
    args=sys.argv[1:]
    tiles=args[:1]==['--tiles']
    root,*paths=map(Path,args[int(tiles):])
    if not paths:
        raise SystemExit(__doc__)
    check=roof_projection if tiles else inspect
    print(json.dumps(check(root,list(cameras(paths))),indent=2))

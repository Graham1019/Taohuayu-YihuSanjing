"""CPU-only inspection of six artistic boat tracks. No windows, GL, or network."""
import sys
sys.dont_write_bytecode = True
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import subprocess
import numpy as np
import shapely as sh

BASE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('SOURCE_TREE', BASE.parent.parent))
SRC = ROOT/'final/westlake'
GEO = SRC/'geo'
ASSET = ROOT/'final/assets/WestLake.bin'
TRACKS = BASE/'orbits-visible.json'
sys.path.insert(0,str(GEO))
from bake import engineered_water
from survey import pos

routes = json.loads(TRACKS.read_text())
N = 8192
# circumscribed disc of 7.6 x 2.6 m, with interpolation and rounding margin
R = 4.03
setups = {
    'pinghu': ['tea','pinghu-maple','pinghu-windows'],
    'leifeng': ['leifeng','santan','leifeng-balcony'],
    'shuangfeng': ['shuangfeng','shuangfeng-ridge'],
    'santan': ['santan-walk','boat','landing','landing-su'],
    'eastTowers':['santan','santan-walk','boat'],
    'eastern': ['liulang-bird','liulang','liulang-walk'],
}

def unit(v):
    return v / np.linalg.norm(v,axis=-1,keepdims=True)

def states(route, theta):
    theta = np.atleast_1d(theta)
    basis = np.array([route['axisX'],route['axisZ']])
    p = route['center'] + np.column_stack([np.cos(theta),np.sin(theta)])@basis
    v = route['omega'] * (np.column_stack([-np.sin(theta),np.cos(theta)])@basis)
    return p, unit(v), np.linalg.norm(v,axis=-1)

def orbit(route):
    return states(route, route['phase'] + np.arange(N) * (2*np.pi/N))

def ellipse(route):
    p = orbit(route)[0]
    return sh.LineString(np.concatenate([p,p[:1]]))

def project(view, p, y=.8):
    eye = view[:3]
    f = unit(view[3:6]-eye)
    r = unit(np.cross(f,[0.,1.,0.]))
    u = np.cross(r,f)
    tangent = np.tan(np.radians(view[6])/2)
    q = np.column_stack([p[:,0],np.full(len(p),y),p[:,1]])-eye
    z = q@f
    return np.column_stack([.5+.5*(q@r)/(z*tangent*16/9),.5-.5*(q@u)/(z*tangent),z,np.linalg.norm(q,axis=-1)])

def save(path, rows):
    with open(path,'w',encoding='utf-8-sig',newline='') as f:
        writer = csv.DictWriter(f,fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)

def validate_source():
    code = (SRC/'LakeTraffic.inl').read_text()
    body = code.split('circuits[]={',1)[1].split('};',1)[0]
    # Validate numeric values, independent of comments and float suffixes.
    lines = [row.split('//')[0] for row in body.splitlines() if '{{' in row]
    assert len(lines)==len(routes)
    for r,row in zip(routes,lines):
        params = [float(v) for v in re.findall(r'[-+]?(?:\d*\.\d+|\d+\.?\d*)(?:[eE][+-]?\d+)?',row)]
        actual = [*r['center'],*r['axisX'],*r['axisZ'],r['omega'],r['phase']]
        assert actual==params, (r['id'],params,actual)

def submit_terrain():
    with open('points.f32','wb') as f:
        for d in routes:
            p,t,_ = orbit(d)
            side = np.column_stack([-t[:,1],t[:,0]])
            for x in [-3.8,-1.9,0.,1.9,3.8]:
                for z in [-1.3,0.,1.3]:
                    (p+t*x+side*z).astype('<f4').tofile(f)

def submit_sight():
    requests = []
    with open('request.tsv','w') as f:
        for d in routes:
            for camera in setups[d['id']]:
                for sec in (0,6,12,20):
                    p,t,_ = states(d,d['phase'] + d['omega']*sec)
                    print(d['id'],camera,sec,*p[0],*t[0],file=f)
                    requests.append((d['id'],camera,sec,p,t))
    with open('request.tsv') as f:
        subprocess.run(['./sight',str(ASSET.parent)],stdin=f,check=True)
    return requests

def runtime_verify():
    moving = np.loadtxt('states.tsv')
    assert moving.shape==(601*len(routes),8)
    errs = []
    for index,d in enumerate(routes):
        data = moving[moving[:,1]==index]
        assert np.array_equal(data[:,0],np.arange(601))
        p,t,v = states(d,d['phase'] + d['omega']*data[:,0])
        dp = np.linalg.norm(p-data[:,2:4],axis=1).max()
        dt = np.linalg.norm(t-data[:,4:6],axis=1).max()
        dv = np.abs(v-data[:,6]).max()
        assert dp < .001 and dt < .00001 and dv < .00001, (d['id'],dp,dt,dv)
        errs.append(dict(route=d['id'],max_position_error_m=round(dp,8),
                         max_heading_vector_error=round(dt,8),max_speed_error_mps=round(dv,8)))
    save('Motion.csv',errs)
    # Prove the animated oar and rower remain inside the disc. A rotation of
    # angle a about a hinge at distance d moves a point by at most |a| d.
    hull = np.fromfile('hull.f32',dtype='<f4').reshape(-1,4).astype(float)
    assert set(hull[:,3]) <= {0.,4.,5.,11.}
    r = np.linalg.norm(hull[:,[0,2]],axis=1)
    for part,axes,hinge,angle in [(4,[0,1],[-2.343,.746],.098),(5,[0,2],[-2.689,.597],.193)]:
        k = hull[:,3]==part
        r[k] += angle * np.linalg.norm(hull[k][:,axes]-hinge,axis=1)
    assert r.max() < R
    print('Animated craft conservative radial bound %.4f m. Position residual < %.6f m.'
          %(r.max(),max(x['max_position_error_m'] for x in errs)+1e-8))
    cruise = np.loadtxt('livecruise.tsv')[:,1:3]
    old = np.loadtxt(GEO/'atlas/Cruise.csv.gz',skiprows=1,delimiter=',')[:,1:3]
    assert cruise.shape==old.shape and np.max(np.abs(cruise-old))<.0001
    views = {v[0]:v[1:].astype(float) for v in np.loadtxt('liveviews.tsv',dtype=str)}
    return sh.LineString(cruise),views

def sight_report(requests,views):
    samples = np.loadtxt('rays.tsv',dtype=str).reshape(len(requests),5,8)
    rows = []
    required = {'tea','shuangfeng','leifeng','boat','santan-walk','santan'}
    for (name,cam,sec,p,t), rays in zip(requests,samples):
        assert all(x==name for x in rays[:,0]) and all(x==cam for x in rays[:,1])
        u,v,z,dist = project(views[cam],p)[0]
        if z<=0 or min(u,v)<0 or max(u,v)>1:
            continue
        span = project(views[cam],np.array([p[0]-t[0]*3.8,p[0]+t[0]*3.8]))[:,0]
        count = int(np.sum(rays[:,5]=='-1'))
        if sec==0 and cam in required:
            assert count==5, (name,cam,count)
            required.remove(cam)
        rows.append(dict(route=name,view=cam,time_s=sec,screen_u=round(u,5),screen_v=round(v,5),
                         metres=round(dist,2),length_1280px=round(np.ptp(span)*1280,2),
                         unobstructed_rays=count))
    assert not required,required
    save('Sightlines.csv',rows)
    # Optical placement only. No radiometric claim in fog, rain or at night.
    for x in rows:
        if x['time_s']==0: print('LOS',x['route'],x['view'],x['screen_u'],x['screen_v'],x['metres'],x['unobstructed_rays'])

def read_terrain():
    with ASSET.open('rb') as f:
        magic,n,k,_ = struct.unpack('<8sIII',f.read(20))
        assert magic==b'WLXH2026'
        verts = np.fromfile(f,dtype='<f4',count=4*n).reshape(n,4)
        ids = np.fromfile(f,dtype='<u4',count=4*k).reshape(k,4)[:,:3]
    verts = verts[ids]
    p = verts[:,:,[0,2]]
    high = verts[:,:,1].max(axis=1)
    return p,p.min(axis=1),p.max(axis=1),high

def hull_depth(terrain,ring):
    # For every triangle touching the swept disc, take its highest vertex.
    # Barycentric height over the touched part cannot exceed this value.
    p,lo,hi,high = terrain
    a = np.array(ring.bounds)
    candidates = np.all(lo<=a[2:]+R+.01,axis=1) & np.all(hi>=a[:2]-R-.01,axis=1)
    tri = sh.polygons(p[candidates])
    touched = sh.dwithin(tri,ring,R+.005)
    assert touched.any()
    return -float(high[candidates][touched].max()),int(touched.sum())

def read_obstacles():
    wall,deck = [],[]
    for line in open('obstacles.tsv'):
        a,*v = line.split()
        (wall if a=='W' else deck).append([float(x) for x in v])
    wall,deck = np.asarray(wall),np.asarray(deck)
    x = deck[:,2:4]*deck[:,4:5]
    z = np.column_stack([-deck[:,3],deck[:,2]])*deck[:,5:6]
    quads = np.stack([deck[:,:2]+i*x+j*z for i,j in ((1,1),(-1,1),(-1,-1),(1,-1))],axis=1)
    instances = np.fromfile('instances.f32',dtype='<f4').reshape(-1,3)
    return [(sh.linestrings(wall[:,:4].reshape(-1,2,2)),wall[:,4]),
            (sh.polygons(quads),np.zeros(len(deck))),
            (sh.points(instances[:,:2]),instances[:,2])]

def separation(ring,obs):
    # Refine only candidates near the shortest member of the bounding-disk
    # set. Coarse 256-gon sagitta is <0.013 m, use 0.1 m guard on both sides.
    coarse = sh.LineString(np.array(ring.coords)[::32])
    values = []
    for geom,radius in obs:
        rough = sh.distance(coarse,geom)-radius
        k = rough <= rough.min()+.20
        values.append(round(float((sh.distance(ring,geom[k])-radius[k]).min()-R),3))
    return values

def check(water,cruise,views):
    obstacles = read_obstacles()
    terrain = read_terrain()
    samples = np.fromfile('samples.f32',dtype='<f4').reshape(len(routes),15,N,2)
    shuangfeng = views['shuangfeng']
    pivot = shuangfeng[[0,2]] + 15.858*unit(shuangfeng[[3,5]]-shuangfeng[[0,2]])
    hazards = {'cruise':(cruise,5.),'flotilla':(sh.Point(pivot),9.),
               'skiff':(sh.Point(-1207.213,-811.903),4.35),
               **{k:(sh.Point(pos(k)),1.) for k in ('west','east','third')}}
    rings = {d['id']:ellipse(d) for d in routes}
    rows = []
    for d,sm in zip(routes,samples):
        k = d['id']
        line = rings[k]
        p,t,v = orbit(d)
        a,b = np.linalg.svd([d['axisX'],d['axisZ']],compute_uv=False)
        # A circle's chord error mapped by the largest singular value.
        sag = a * (1-np.cos(np.pi/N))
        assert sag<.00002 and np.hypot(3.8,1.3)+sag+.01 < R
        vmax,vmin = a*abs(d['omega']), b*abs(d['omega'])
        assert vmin>=1.3 and vmax<=1.95
        assert np.all(np.isfinite(sm)) and np.max(sm[:,:,1])<0
        bed = -float(sm[:,:,0].max())
        bound,hits = hull_depth(terrain,line)
        coast = line.distance(water.boundary)-R
        assert water.contains(line) and coast>40 and bed>=2. and bound>=1.5,(k,coast,bed,bound)
        distances = {h:round(line.distance(shape)-R-radius,3) for h,(shape,radius) in hazards.items()}
        pair = min(other.distance(line)-2*R for j,other in rings.items() if j!=k)
        assert pair>200. and min(distances.values())>50.,(k,pair,distances)
        wall,deck,inst = separation(line,obstacles)
        assert min(wall,deck,inst)>20.,(k,wall,deck,inst)
        rows.append(dict(route=k,x0=round(p[0,0],4),z0=round(p[0,1],4),
                         period_s=round(2*np.pi/d['omega'],3),vmin=round(vmin,4),vmax=round(vmax,4),
                         depth_sample_m=round(bed,4),depth_bound_m=round(bound,4),faces=hits,
                         shore_m=round(coast,3),other_m=round(pair,3),
                         **{h+'_m':v for h,v in distances.items()},
                         wall_m=wall,deck_m=deck,instance_m=inst))
        print(k,'v=%.3f..%.3f depth=%.4f bound=%.4f bank=%.2f player=%.2f pair=%.2f'%(vmin,vmax,bed,bound,coast,distances['cruise'],pair))
    save('Clearances.csv',rows)
    print('Inspected',len(routes)*N*15,'runtime hull points plus',sum(r['faces'] for r in rows),'intersected terrain faces.')

def hashes():
    targets = [ASSET,TRACKS,SRC/'LakeTraffic.inl',SRC/'Scull.inl',SRC/'ReedShade.inl',SRC/'Life.cpp',SRC/'West.hpp',
               ROOT/'final/assets/shaders/westShape.glsl',SRC/'architecture/ArchitectureViews.inl',
               GEO/'atlas/Cruise.csv.gz',SRC/'West.cpp',SRC/'Model.hpp',ROOT/'final/src/WestGPU.inl',
               GEO/'bake.py',GEO/'survey.py',BASE/'sight.cpp',BASE/'validate.py']
    with open('SHA256.txt','w') as f:
        for file in targets:
            digest = hashlib.sha256(file.read_bytes()).hexdigest()
            print(digest,os.path.relpath(file,BASE),sep='  ',file=f)
if __name__=='__main__':
    os.chdir(BASE)
    validate_source()
    submit_terrain()
    req = submit_sight()
    cruise,views = runtime_verify()
    sight_report(req,views)
    check(engineered_water(),cruise,views)
    hashes()

"""A geometry-only estimate of clear area in the five actual WLM payloads.

Clouds, fog, view-dependent mips and front-to-back occlusion are deliberately
excluded. The unprojected result is in prototype square metres. For the fully
scaled specimen multiply both areas by the squared planting scale. The optional
camera test projects this one tree without wind and compares its silhouettes.
"""
import argparse,csv,struct,sys,subprocess,tempfile
from pathlib import Path
from math import pi,cos,sin,tan
import numpy as np
from PIL import Image

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[2]/'tools'/'studio'))
from cook import format_v1

def mesh(path):
    with path.open('rb') as file:
        magic,stride,count,ni,checksum,*_=struct.unpack('<4sIIII6f',file.read(44))
        if (magic,stride)!=(b'WLM1',40):raise ValueError(path)
        vertices=np.fromfile(file,format_v1,count)
        index=np.fromfile(file,'<u4',ni)
    return vertices[index].reshape(-1,3)

def probes(power):
    """Hammersley samples folded onto a triangle, equal weights."""
    n=1<<power
    i=np.arange(n,dtype=np.uint32)
    v=np.zeros(n)
    for bit in range(power):v+=((i>>bit)&1)*(2.**(-bit-1))
    v+=.5/n
    u=np.sqrt((i+.5)/n)
    return np.stack((1.-u,u*(1.-v),u*v),axis=1)

def mask(a,atlas,legacy):
    """Bilinear samples of the unscaled base level, before mip generation."""
    n=atlas.shape[0]
    x,y=((a%1.)*n-.5).T
    i=np.floor(x).astype(np.int32);j=np.floor(y).astype(np.int32)
    p=x-i;q=y-j
    ink=((1.-p)*(1.-q)*atlas[j%n,i%n]+p*(1.-q)*atlas[j%n,(i+1)%n]
          +(1.-p)*q*atlas[(j+1)%n,i%n]+p*q*atlas[(j+1)%n,(i+1)%n])
    live=ink>=.479*255
    if legacy:
        # Include the old aperture used by folded nursery cards.
        x,y=(a*4.%1.).T
        sx,sy=abs(x*2.-1.),abs(y*2.-1.)
        teeth=np.sin(38.*x+17.12*y)*np.sin(49.281*y-13.*x)
        edge=np.maximum(sx,sy)+.211*np.maximum(0.,sx+sy-1.2)+.042*teeth
        live&=(a[:,0]<=1.)|(edge<=.958)
    return live

def cached_ratio(pattern,atlas,legacy):
    samples={}
    def measure(uv):
        key=tuple(uv)
        if key not in samples:
            samples[key]=np.mean(mask(pattern@uv.reshape(3,2),atlas,legacy))
        return samples[key]
    return measure

def unprojected(key,lod,t,ratio):
    k=t[:,0]['k']
    sheets=t[k==38]
    if not len(sheets):
        return [key,lod,len(t),0,int(np.count_nonzero(k==43)),0.,0.,0.,'']
    a,b,c=sheets['p'].astype(np.float64).transpose(1,0,2)
    area=.5*np.linalg.norm(np.cross(b-a,c-a),axis=1)
    st,ids=np.unique(sheets['uv'].reshape(-1,6),return_inverse=True,axis=0)
    live=np.asarray([ratio(u) for u in st])[ids.ravel()]
    gross=area.sum()
    visible=live@area
    return [key,lod,len(t),len(sheets),int(np.count_nonzero(k==43)),round(gross,3),
            round(visible,3),round(gross-visible,3),round(visible/gross*100,3)]

def unit(a):
    return a/np.linalg.norm(a)

def tip_level(cam):
    """Separate static Art-mode choice before the temporal hold window."""
    origin,angle,scale,_,_=LOCATIONS['qy-dawn']
    x,h,z=(-.1492,2.7509,-1.8924)
    centre=np.array([x*cos(angle)-z*sin(angle),h,x*sin(angle)+z*cos(angle)])*scale+origin
    eye=np.asarray([float(cam['eye_'+c]) for c in 'xyz'])
    factor=tan(float(cam['fov_y'])*pi/360.)/.472*(1080/int(cam['height']))
    d=np.linalg.norm(centre-eye)*factor/scale
    return int(np.searchsorted([2.8,5.4,14.],d,side='right'))

# From the unmodified Copper planting records. qy-dawn-tips shares the
# first pivot with qy-dawn. Pose, tilt and autumn phase are all per plant.
LOCATIONS={
    'qy-dawn':((-1655.47998,.693511486,-892.718018),2.4,1.619,.897,.794232309),
    'qy-reed':((-1657.31995,.803057432,-898.719971),.39,1.446,.477,.768016934),
    'qy-flare':((-1657.64294,.667973757,-907.020996),1.232,1.499,.79,.760069847),
    'qy-lee':((-1661.22998,.640892506,-911.77002),-1.469,1.412,.427,.749374807)}

def registered(t,cam,model='qy-dawn'):
    """Register one planted tree under the static lean and autumn mask."""
    origin,angle,scale,hue,phase=LOCATIONS[model.removesuffix('-tips')]
    q=np.asarray(origin)
    r=np.asarray([[cos(angle),0,-sin(angle)],[0,1.,0],[sin(angle),0,cos(angle)]])
    layer=t[:,0]['k']
    chosen=(t[:,0]['part']+.779*phase)%1.
    t=t[(layer==32)|(chosen<.868)]
    local=t['p'].reshape(-1,3)
    pos=local@r.T*scale+q
    h=local[:,1:2]
    def smooth(u):
        t=np.clip(u,0.,1.)
        return t*t*(3.-2.*t)
    wood=(t['k'].reshape(-1)==32)[:,None]
    radius=np.linalg.norm(local[:,[0,2]],axis=1,keepdims=True)
    ridge=.616+.633*smooth((q[1]-.48)/1.23)
    edge=np.maximum(0.,radius-ridge)
    rest=ridge+edge/(1.+edge*2.84)
    fall=(1.-smooth((h+.019)/.26))*wood
    pos[:,[0,2]]-=(pos[:,[0,2]]-q[[0,2]])*np.maximum(0.,radius-rest)*fall/np.maximum(.001,radius)
    pos[:,1:2]-=edge*fall*.356*scale
    w=np.clip((h-.21)/6.3,0.,1.)
    pos[:,[0,2]]+=(w*w*(3.-2.*w))*scale*(np.array([2*phase-1.,2*hue-1.])*.37
                  +np.array([.182,.123])*np.sin(phase*pi*2+.91*h))
    eye=np.array([float(cam['eye_'+c]) for c in 'xyz'])
    aim=unit(np.array([float(cam['dir_'+c]) for c in 'xyz']))
    right=unit(np.cross(aim,[0,1,0]));up=unit(np.cross(right,aim))
    h=int(cam['height']);w=int(cam['width'])
    focal=h*.5/tan(float(cam['fov_y'])*pi/360.)
    vector=pos-eye
    x,y,z=vector@right,vector@up,vector@aim
    if z.min()<=float(cam['near']):raise ValueError('Camera crosses mesh near plane')
    uv=t['uv'].reshape(-1,2).copy()
    uv[t['k'].ravel()!=38]=-1.
    return np.column_stack((w*.5+x*focal/z,h*.5-y*focal/z,1./z,uv/z[:,None])).astype('<f4')

def rasterizer(prog,atlas,cam,t,model):
    h=int(cam['height']);w=int(cam['width'])
    corners=registered(t,cam,model)
    header=struct.pack('<4I',w,h,len(atlas),len(corners)//3)
    data=header+atlas.tobytes()+corners.tobytes()
    result=subprocess.check_output([str(prog)],input=data)
    return np.frombuffer(result,np.uint8).reshape(h,w).copy()

def snapshots(args,atlas,trees,branches):
    cameras={}
    for filename in args.stations:
        with filename.open(encoding='utf-8-sig') as table:
            for r in csv.DictReader(table):
                if r['frame'] in args.frames:cameras[r['frame']]=r
    with tempfile.TemporaryDirectory() as tmp:
        prog=Path(tmp)/'outline'
        subprocess.run(['c++','-std=c++17','-O3',str(HERE/'outline.cpp'),'-o',str(prog)],check=True)
        rows=[]
        for frame in args.frames:
            cam=cameras[frame]
            if branches and args.projected_tips:
                detail=tip_level(cam)
                print(frame,'uses independent tip level',detail)
            prev=None
            for lod,t in enumerate(trees):
                if branches:
                    level=detail if args.projected_tips else min(lod,3)
                    t=np.concatenate([t,branches[level]])
                picture=rasterizer(prog,atlas,cam,t,args.model)
                Image.fromarray(picture).save(args.dest/f'{frame}-L{lod}.png')
                if prev is not None:
                    # Aggregate a fixed 12 x 12 pixel window independently
                    # of the exact phase of fine leaves within that window.
                    def local(p):
                        h,w=p.shape
                        p=p[:(h//12)*12,:(w//12)*12]
                        return p.reshape(h//12,12,w//12,12).mean((1,3))
                    union=np.maximum(prev,picture).sum()
                    overlap=np.minimum(prev,picture).sum()/union
                    u,v=local(prev),local(picture)
                    gap=np.abs(u-v).sum()/np.maximum(u,v).sum()
                    jump=picture.sum()/prev.sum()-1.
                    rows.append([frame,lod-1,lod,round(prev.sum()/255),round(picture.sum()/255),
                                 round(100*jump,2),round(100*overlap,2),round(100*gap,2)])
                prev=picture
    save(args.dest/'transition.csv',
         'frame,from,to,coverage_a,coverage_b,delta_pct,iou_pct,local12_gap_pct',rows)

def save(path,fields,rows):
    with path.open('x',newline='') as out:
        writer=csv.writer(out)
        writer.writerow(fields.split(','))
        writer.writerows(rows)
    print(path.read_text())

def main():
    p=argparse.ArgumentParser()
    p.add_argument('dest',type=Path)
    p.add_argument('root',type=Path,help='Parent of studio/botany')
    p.add_argument('--model',default='qy-dawn')
    p.add_argument('--levels',type=int)
    tips=p.add_mutually_exclusive_group()
    tips.add_argument('--pair-tips',action='store_true',
                   help='Include the separate lake-facing fork in static silhouettes using levels 0,1,2,3,3')
    tips.add_argument('--projected-tips',action='store_true',
                    help='Hold the lake-facing fork at its independent Art-mode level during a body sweep')
    p.add_argument('--atlas',type=Path,default=HERE/'feather.png')
    p.add_argument('--legacy',type=Path,help='branch-atlas.rgba from bank_probe.py')
    p.add_argument('--baseline',type=Path,help='Old assets root')
    p.add_argument('--power',type=int,default=16)
    p.add_argument('--stations',type=Path,nargs='+')
    p.add_argument('--frames',nargs='+',default=['m0018','m0084'])
    args=p.parse_args()
    if args.levels is None:args.levels=4 if args.model=='qy-dawn-tips' else 5
    if not 1<=args.levels<=(4 if args.model=='qy-dawn-tips' else 5):p.error('Bad level count')
    args.dest.mkdir(parents=True,exist_ok=True)
    jobs=[]
    if args.legacy:
        jobs.append(('spire',args.baseline or args.root,
                     np.fromfile(args.legacy,np.uint8).reshape(1024,1024,4)[...,3]))
    alpha=np.asarray(Image.open(args.atlas))[::-1,:,3].copy()
    jobs.append((args.model,args.root,alpha))
    pattern=probes(args.power)
    rows=[]
    for key,root,ink in jobs:
        count=5 if key=='spire' else args.levels
        trees=[mesh(root/'studio'/'botany'/f'{key}-{j}.wlm') for j in range(count)]
        sample=cached_ratio(pattern,ink,key=='spire')
        for j,t in enumerate(trees):
            rows.append(unprojected(key,j,t,sample))
    branches=[]
    if args.pair_tips or args.projected_tips:
        if args.model!='qy-dawn':raise ValueError('The tip group belongs to Quyuan Dawn')
        for level in range(4):
            piece=mesh(args.root/'studio'/'botany'/f'qy-dawn-tips-{level}.wlm')
            rows.append(unprojected('qy-dawn-tips',level,piece,sample))
            branches.append(piece)
    save(args.dest/'area.csv',
         'tree,lod,triangles,panels_tri,needles_tri,gross_m2,ink_m2,clear_m2,retained_pct',rows)
    if args.stations:
        if args.model.removesuffix('-tips') not in LOCATIONS:raise ValueError('Unknown plant registration')
        snapshots(args,alpha,trees,branches)

if __name__=='__main__':main()

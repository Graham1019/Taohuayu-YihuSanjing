"""Validate the source loops and cooked WLM1 streams for the north-facing lower roof."""
from pathlib import Path
import sys,json,hashlib
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(HERE),str(ART/'yinxun/court')]
import numpy as np
from verify_court import read,require,heights
from contours import roof
from sections import (OLD,M,D,SCHEME,ROLL,FACE,FRAME,AX,P,ring,group,
                      extents,material,outlets,LABELS)

def retain(old,new):
    removed={OLD+'F',OLD+'筒瓦当 · M',OLD+'筒瓦当 · F'}
    require(old.keys()-new.keys()==removed and new.keys()-old.keys()==set(SCHEME),'Unexpected inventory')
    n=0
    for name,source in old.items():
        if name in removed:
            require((source['k']==7).all(),'Non-tile removed')
            continue
        after=new[name]
        if name in (M,D):
            require((source['k'][:,0]==7).sum()==(1768 if name==M else 5152),'Original clay')
            source=source[source['k'][:,0]!=7]
            after=after[after['k'][:,0]!=7]
            require(len(after)==(1716 if name==M else 858),'Changed timber')
        require(source.tobytes()==after.tobytes(),'Changed cooked triangle '+name)
        n+=len(after)
    return n

def bearings(before,after):
    old=before[M]
    old=np.concatenate([old[old[:,0,11]==7],before[OLD+'筒瓦当 · M']])
    fresh=after[M]
    fresh=fresh[fresh[:,0,11]==7]
    errors=[];gauge=[];diameter=[];hub=[];press=[];foot=[];inset=[];neck=[]
    for i in range(-19,20):
        c,r,_=ring(old,i,3)
        t,q,n=ring(fresh,i,4)
        errors.append(np.linalg.norm(t-c))
        gauge.append(abs(r-q));diameter.append(q*2.)
        require(abs(i*P-t[0])<.000003,'Pitch')
        face=group(after[FACE],i)
        count=(len(face)-368)//12
        require(count in (32,36,52) and 12*count+368==len(face),'Mould tessellation')
        relief=(face[:,:,:3]-t-.024*AX)@FRAME
        annulus=np.unique(relief[:12*count].reshape(-1,3),axis=0)
        require(len(annulus)==7*count,'Ring sections')
        inner=annulus[np.argsort(np.linalg.norm(annulus[:,:2],axis=1))[:count]]
        inset.extend(-inner[:,2])
        boss=relief[-80:]
        require(len(np.unique(boss.reshape(-1,3),axis=0))==49,'Hub')
        for leaf in relief[12*count:-80].reshape(8,36,3,3):
            points=np.unique(leaf.reshape(-1,3),axis=0)
            require(len(points)==25,'Petal vertices')
            foot.append(points[:,2].min());press.append(points[:,2].max())
            root=points[np.argmin(np.linalg.norm(points[:,:2],axis=1)),:2]
            hub.extend(heights(boss,[root]))
        roll=group(after[ROLL],i).reshape(-1,17)
        start=roll[abs(roll[:,6])<1e-6,:3]
        require(len(start)>10,'Missing first course')
        radial=(start-t)@FRAME
        neck.extend(q-np.linalg.norm(radial[:,:2],axis=1))
    require(max(errors)<.000003 and max(gauge)<.000002,'Bearing changed')
    require(min(inset)>.0006 and max(foot)<-.00027 and min(hub)>.0001,'Unseated stamp')
    require(len(press)==312 and .0018<min(press)<=max(press)<.005,'Stamped relief')
    require(min(neck)>.003 and max(neck)<.004,'Neck clearance')
    return dict(bearings=len(errors),max_offset_m=float(max(errors)),max_radius_delta_m=float(max(gauge)),
        diameter=extents(diameter),lip_seat=extents(inset),petals=len(press),peak=extents(press),
        petal_foot=extents(foot),hub_clearance=extents(hub),neck_depth_below_gauge=extents(neck))

def main(base,dest):
    before,old,pre=read(base,'qy')
    after,new,post=read(dest,'qy')
    preserved=retain(old,new)
    require(pre['qy-s']==post['qy-s'],'Shell changed')
    master=hashlib.sha256((dest/"QuyuanPavilion.blend").read_bytes()).hexdigest()
    for layer in post:
        report=json.loads((dest/'audit/architecture'/(layer+'.json')).read_text())
        require(not any(report[key] for key in LABELS),'Mesh warnings '+layer)
        require(report['source_sha256']==master and report['sha256']==post[layer]['sha256'],'Stale audit '+layer)
    delta={k:{field:post[k][field]-pre[k][field] for field in ('triangles','bytes')} for k in post}
    a=json.loads((base/'readback.json').read_text())
    b=json.loads((dest/'readback.json').read_text())
    for key,v in a.items():
        if key not in ('objects','triangles'):require(v==b[key],'Physical check '+key)
    require(sum(layer['triangles'] for layer in post.values())==b['triangles'],'Cumulative master')
    b_intersect=b['north_intersections']
    for k,n in {'roll-pan':76,'cast-plate':76,'pan-bed':0,'cast-roll':39,
                'pan-plate':38,'plate-bead':38,'roll-bed':39,
                'roll-hipR':8,'roll-hipL':8,'pan-hipR':8,'pan-hipL':8}.items():
        require(b_intersect[k][0]==n,'Contact '+k)
    before={k:v.astype(float) for k,v in before.items() if k in (M,OLD+'筒瓦当 · M')}
    after={k:v.astype(float) for k,v in after.items()}
    out=dict(unchanged_packed_triangles=preserved,delta=delta,layers=post,
        fittings=material(after),contours=roof(after,heights),bearing=bearings(before,after),outlets=outlets(after,heights))
    (dest/'north-return.json').write_text(json.dumps(out,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(out,ensure_ascii=False))
if __name__=='__main__':main(*(Path(p) for p in sys.argv[1:]))

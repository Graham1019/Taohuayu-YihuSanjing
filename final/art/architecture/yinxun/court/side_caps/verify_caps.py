"""Check the six end groups and all preserved triangles against the fitted gables."""
from pathlib import Path
import sys,hashlib,json
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART/'yinxun/court'),str(ART)]
import numpy as np
from verify_court import read,heights
from guard import AXIS,PREFIX,take,fit_centre,PARTS,PITCH,names,local,separate,require
import registration as reg

def rays(objects,eye,direction,points):
    # Actual recorded support views. All checked triangles are in front of
    # the near plane. Interpolate with perspective-correct depth.
    x,h,z=eye
    u,v,w=direction
    eye=np.asarray(reg.local((x,-z,h),reg.TERRACE_ANGLE,reg.TERRACE))
    look=np.asarray(reg.local((reg.CENTRE[0]+u,reg.CENTRE[1]-w,v),reg.TERRACE_ANGLE,0.))
    look/=np.linalg.norm(look)
    right=np.cross(look,[0.,0.,1.]);right/=np.linalg.norm(right)
    matrix=np.column_stack((right,np.cross(right,look),look))
    focal=540./np.tan(np.deg2rad(18.5))
    result=[]
    _,seal,shield,roll=names('西')
    def depth(mesh):
        screen=(mesh[:,:,:3].astype(float)-eye)@matrix
        mask=(screen[:,:,2]>.11).all(1)
        screen=screen[mask]
        screen[:,:,:2]=[960.,540.]+screen[:,:,:2]*[focal,-focal]/screen[:,:,2:]
        a=screen[:,0,:2]
        d=screen[:,1,:2]-a
        e=screen[:,2,:2]-a
        det=d[:,0]*e[:,1]-d[:,1]*e[:,0]
        valid=abs(det)>1.e-8
        det[~valid]=1.
        out=[]
        for x,y in points:
            r=[x+.5,y+.5]-a
            i=(r[:,0]*e[:,1]-r[:,1]*e[:,0])/det
            j=(d[:,0]*r[:,1]-d[:,1]*r[:,0])/det
            hit=valid&(i>=0)&(j>=0)&(i+j<=1)
            if hit.any():
                ds=1./np.sum(np.stack([1.-i-j,i,j],1)[hit]/screen[hit,:,2],1)
                out.append(ds.min())
            else:out.append(np.inf)
        return np.array(out)
    head=depth(objects[seal])
    plate=depth(objects[shield if shield in objects else roll])
    require(np.isfinite(head).all(),'Missed stop')
    if shield in objects:
        require((depth(objects[roll])>head).all() and (plate>head).all(),'Exposed through rim')
    return ['clear' if not np.isfinite(v) else round(1000.*float(v),4) for v in plate-head]

def view_tests(before,after):
    shots={
        'm0305':((-1690.9735107,4.0516915321,-896.51513672),
                 (.92337155342,.19513969123,.33061391115),
                 [(614,300),(614,307),(614,323),(614,330),(822,320),(822,328)]),
        'm0345':((-1690.9022217,3.9392094612,-895.80181885),
                 (.915563941,.29396647215,-.27445670962),
                 [(645,199),(627,212),(479,378)])}
    result={}
    for label,shot in shots.items():
        old,new=[rays(x,*shot) for x in (before,after)]
        require(min(old)<0.<max(old),'No crossing in original')
        result[label]=dict(pixels=shot[2],before_delta_mm=old,after_delta_mm=new)
    return result

def compare(source,dest):
    before,old,start=read(source,'quay')
    after,new,finish=read(dest,'quay')
    sha=hashlib.sha256((dest/'QuyuanTerrace.blend').read_bytes()).hexdigest()
    for key,layer in finish.items():
        rec=json.loads((dest/'audit/architecture'/(key+'.json')).read_text())
        require(rec['source_sha256']==sha and rec['sha256']==layer['sha256'],'Stale receipt')
        require(not any(rec[k] for k in ('coincident_triangles','degenerate_rejected',
            'opposed_normals','uv_flat','uv_repaired')),'Mesh issue')
    require(start['quay-f']==finish['quay-f'],'Changed lap layers')
    require(len(before)==129 and set(before)<=set(after) and
            set(after)-set(before)=={names(side)[2] for side,_,_ in PARTS},'Unexpected object')
    expected={k for side,_,_ in PARTS for k in names(side)}
    expected.update(PREFIX+side+'瓦 · M' for side,_,_ in PARTS)
    kept=0
    for k,t in old.items():
        if k not in expected:
            require(t.tobytes()==new[k].tobytes(),'Changed neighbour '+k)
            kept+=len(t)
    _,details=separate(after,heights)
    for side,sign,part in PARTS:
        fascia,cap,shield,roll=names(side)
        # Thirty existing fascia cells. Height, material colour, shading
        # normals, roof sheet and previously recessed lime must stay.
        x,y=before[fascia],after[fascia]
        mask=y[:,0,12]==part
        others=~mask
        require((x[mask,:,12]==-1).all() and np.array_equal(x[:,:,:6],y[:,:,:6]) and
                np.array_equal(x[:,:,8:12],y[:,:,8:12]),'Altered fascia')
        require(old[fascia][others].tobytes()==new[fascia][others].tobytes(),'Gable change')
        kept+=int(others.sum())
        # The central repeat and the two outer sets of roundels were
        # separate sources. Preserve the mixed object's timber exactly.
        wing=PREFIX+side+'瓦 · M'
        mask=old[wing]['k'][:,0]==5
        require(mask.sum()==1188 and old[wing][mask].tobytes()==new[wing].tobytes(),
                'Changed projecting rafters')
        kept+=int(mask.sum())
        original=local(np.concatenate([before[cap],before[wing][~mask]]),sign)
        rebuilt=local(after[cap],sign)
        require(len(original)==1836,'Previous repetition')
        centres={}
        for i in range(-13,14):
            coords=np.unique(take(original,i).reshape(-1,3),axis=0)
            v=coords[np.argsort(coords@AXIS)[14:28]]
            ref=v.mean(0)-AXIS*.014
            r=np.linalg.norm(v-v.mean(0),axis=1).mean()
            pts=np.unique(take(rebuilt,i).reshape(-1,3),axis=0)
            p,lip=fit_centre(pts)
            offset=pts-p
            radial=np.linalg.norm(offset-(offset@AXIS)[:,None]*AXIS,axis=1)
            require(len(coords)==42 and np.linalg.norm(p-ref)<.000004
                    and abs(radial.max()-r)<.000004,'Changed original roundels')
            centres[i]=(p,r)
        # The original roll now ends inside the recessed seat. Position,
        # chart and material of the next and all following stations stay.
        x=local(before[roll],sign)
        drop=(before[roll][:,0,11]==7)&(x[:,:,2].min(1)>.010)
        require(drop.sum()==832,'Original plate inventory')
        a,b=before[roll][~drop],after[roll]
        require(a.shape==b.shape and np.array_equal(a[:,:,8:],b[:,:,8:]),'Course shift')
        x=x[~drop]
        y=local(b,sign)
        edge=(a[:,:,11]==7)&(x[:,:,2]>.071)&(x[:,:,2]<.085)
        positions=np.unique(x[edge],axis=0)
        require(len(positions)==162,'Leading tile sections')
        require(np.array_equal(a[~edge,:3],b[~edge,:3]) and np.array_equal(a[~edge,6:],b[~edge,6:]),
                'Upper station moved')
        for i,(p,r) in centres.items():
            row=np.unique(y[edge & (abs(x[:,:,0]-i*PITCH)<.09)],axis=0)
            d=(row-p)@AXIS
            require(len(row)==6 and abs(d+.058).max()<.000004 and
                    np.linalg.norm(row-p-d[:,None]*AXIS,axis=1).max()<.95*r,
                    'Changed leading section')
        # The next station's interpolated normals can affect the second
        # band as well. No change is permitted farther up the roof.
        local_zone=(a[:,0,11]==7)&(x[:,:,2].max(1)>-.225)
        prior=old[roll][~drop]
        require(prior[~local_zone].tobytes()==new[roll][~local_zone].tobytes(),'Changed upper tiles')
        identical=np.all(prior==new[roll],axis=1)
        kept+=int(identical.sum())
        changed=np.unique(x[np.any(x!=y,axis=2)],axis=0)
        require(len(changed)==162 and (~identical).sum()==540,'Unexpected roll edit')
        details[side]['moved_leading_vertices']=len(changed)
        details[side]['changed_roll_triangles']=int((~identical).sum())
    def size(d,k):
        return sum(v[k] for v in d.values())
    require(size(start,'triangles')==217054 and kept==210518,'Previous inventory')
    report=dict(previous_triangles=size(start,'triangles'),triangles=size(finish,'triangles'),
        added_bytes=size(finish,'bytes')-size(start,'bytes'),unchanged_packed_triangles=kept,
        views=view_tests(before,after),details=details,layers=finish)
    return report

def run(src,dst):
    report=compare(src,dst)
    if (dst.parent/'contacts.json').is_file() and (src.parent/'contacts.json').is_file():
        old,new=[json.loads((p.parent/'contacts.json').read_text()) for p in (src,dst)]
        key='QuyuanTerrace.blend'
        require(new[key].pop('objects')==131 and old[key].pop('objects')==129,'Object counts')
        require(new[key].pop('triangles')==report['triangles'] and
                old[key].pop('triangles')==217054,'Triangle counts')
        require(old==new,'Proxies, lighting or visibility changed')
    (dst/'side-caps.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(report,ensure_ascii=False))

if __name__=='__main__':
    run(*(Path(p) for p in sys.argv[1:]))

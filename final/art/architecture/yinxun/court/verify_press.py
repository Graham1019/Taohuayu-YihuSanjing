"""Compare source arrays, arbitrary angular seams and contact of the fine pressed clay."""
from pathlib import Path
import argparse,csv,json,sys
import numpy as np
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART),str(ART/'yinxun/court')]
import registration as reg
from verify_court import read,require,heights,scale
AXIS=np.array((1.,0.,.032))/np.hypot(1.,.032)
Y=np.array((0.,1.,0.))
UP=np.cross(AXIS,Y)
FRAME=np.column_stack((Y,UP,AXIS))
PITCH=5.242/23.
PREFIX=('东南翼 · 下檐 · ','东次间 · 下檐 · ','东北翼 · 下檐 · ')
CASING=('东南翼 · 下檐 · 瓦当 · M','东次间 · 下檐 · 瓦当 · M','下檐 · 东瓦 · M')
LANES=(range(-22,-13),range(-13,14),range(14,23))
FACE='勾头收口 · F'
EDGE='滴水下沿 · F'
def cameras(paths):
    for path in paths:
        for row in csv.DictReader(open(path,encoding='utf-8-sig')):
            x,h,z=[float(row['eye_'+a]) for a in 'xyz']
            u,v,w=[float(row['dir_'+a]) for a in 'xyz']
            eye=np.array(reg.local((x,-z,h),reg.FRAME_ANGLE,reg.STAGE))
            d=np.array(reg.local((reg.CENTRE[0]+u,reg.CENTRE[1]-w,v),reg.FRAME_ANGLE,0.))
            d/=np.linalg.norm(d)
            right=np.cross(d,[0.,0.,1.]);right/=np.linalg.norm(right)
            half=np.array([float(row['width']),float(row['height'])])*.5
            f=half[1]/np.tan(np.deg2rad(float(row['fov_y'])*.5))
            yield row['frame'],eye,np.column_stack((right,np.cross(right,d),d)),half,f,float(row['near'])
def rate(points,views):
    # Compare each sampled edge at the crown to the local arc,
    # interpolating axial runoff and the small change in gauge.
    strips=[]
    for center,ring in points:
        q=(ring-center)@FRAME
        a=np.arctan2(q[:,1],q[:,0])
        order=np.argsort(a)
        radius=np.linalg.norm(q[order,:2],axis=1)
        depth=q[order,2]
        theta=np.sort(a)
        alpha=np.linspace(0.,1.,9)
        t=theta[:,None]+np.diff(np.r_[theta,theta[0]+2*np.pi])[:,None]*alpha
        def interp(y):return y[:,None]+(np.roll(y,-1)-y)[:,None]*alpha
        strips.append(center+interp(depth)[:,:,None]*AXIS+interp(radius)[:,:,None]*(
           np.cos(t)[:,:,None]*Y+np.sin(t)[:,:,None]*UP))
    sampled=np.concatenate(strips)
    per=np.cumsum([0]+[len(s) for s in strips])
    worst=np.zeros(len(strips));shots=['']*len(strips)
    for name,eye,cam,half,f,near in views:
        p=(sampled-eye)@cam
        if p[:,:,2].max()<=near:continue
        screen=half+p[:,:,:2]*[f,-f]/np.maximum(.000001,p[:,:,2:])
        on=((screen>=0.)&(screen<2.*half)).all(2)&(p[:,:,2]>near)
        if not on.any():continue
        a,b=screen[:,0],screen[:,-1];chord=b-a
        h=np.clip(((screen-a[:,None,:])*chord[:,None,:]).sum(2)/
                  np.maximum((chord*chord).sum(1)[:,None],1e-12),0.,1.)
        dist=np.linalg.norm(screen-a[:,None,:]-h[:,:,None]*chord[:,None,:],axis=2)
        errors=np.maximum.reduceat(np.where(on,dist,0.).max(1),per[:-1])
        for k in np.where(errors>worst)[0]:
            worst[k]=errors[k];shots[k]=name
    return {i-22:dict(n=len(points[i][1]),px=round(float(e),4),shot=shots[i])
            for i,e in enumerate(worst)}

PLATE='滴水 · D'

def retrace(original,split,ax):
    """Each new triangle must be contained in one old triangle.
    Bound errors in position, authored UV and pigment from the old barycentrics.
    """
    dims=(1,2) if ax==0 else (0,1)
    q=original[:,:,dims]
    target=split[:,:,dims]
    # Each row matrix maps the selected planar coordinates to barycentrics.
    mat=np.concatenate((q,np.ones((*q.shape[:2],1))),axis=-1)
    test=np.concatenate((target,np.ones((*target.shape[:2],1))),axis=-1)
    weights=test[:,None]@np.linalg.inv(mat)
    pick=np.argmax(weights.min((2,3)),axis=1)
    w=weights[np.arange(len(pick)),pick]
    require(w.min()>-.00025,'Crossed drip diagonal')
    authored=original[pick,:,:11]
    diff=np.abs(w@authored-split[:,:,:11])
    err=[float(diff[:,:,ids].max()) for ids in (slice(0,3),slice(3,6),slice(6,8),slice(8,11))]
    require(max(err)<.00001,'Changed support chart or pigment')
    def area(v):
        a,b,c=v.transpose(1,0,2)
        delta=(b-a)[:,0]*(c-a)[:,1]-(b-a)[:,1]*(c-a)[:,0]
        require(delta.min()>1.e-10,'Inverted panel')
        return delta.sum()
    require(abs(area(q)-area(target))<1.e-9,'Panel area')
    return err

def inspect_panels(old,new,before,after):
    """All old packed corners survive. Split only the face and top of each plate."""
    def unique(a):return {q.tobytes() for q in a.ravel()}
    prior=unique(before)
    require(prior<=unique(after),'Lost original packed drip corner')
    n=len(old)//48
    require(n in (9,26) and len(old)==n*48 and len(new)==n*192,'Unexpected plate count')
    # Thirty-five unchanged triangles on the back and underneath each drip.
    require(before.reshape(n,48,3)[:,:35].tobytes()==after.reshape(n,192,3)[:,:35].tobytes(),
            'Changed side or underside of drip')
    samples=[];errors=[]
    for src,dst in zip(old.reshape(n,48,3,-1),new.reshape(n,192,3,-1)):
        p,inv=np.unique(dst[:,:,:3].reshape(-1,3),axis=0,return_inverse=True)
        require(len(p)==98,'New support count')
        ids=inv.reshape(-1,3)
        ab=np.column_stack((ids.ravel(),np.roll(ids,-1,axis=1).ravel()))
        # Each boundary is shared by exactly two triangles with opposite winding.
        edges,counts=np.unique(np.sort(ab,axis=1),axis=0,return_counts=True)
        require((counts==2).all() and len(np.unique(ab,axis=0))==len(ab),'Open drip surface')
        for ax in (0,2):
            a=src[src[:,0,3+ax]>.99999]
            b=dst[dst[:,0,3+ax]>.99999]
            errors.append(retrace(a,b,ax))
            if ax==0:
                xy=np.unique(b[:,:,1:3].reshape(-1,2),axis=0)
                samples.append(int((xy[:,1]>xy[:,1].max()-.0345).sum()))
                require(len(xy)==85 and samples[-1]>=40,'Unlit shoulders')
    err=np.max(errors,axis=0).tolist()
    return dict(plates=n,points_added=n*72,old_packed_corners=len(prior),
                intact_back_and_side_triangles=35*n,min_upper_samples=min(samples),
                max_error=dict(zip(('position_m','normal','uv_m','colour'),err)))

def extents(v):
    return dict(lo_mm=round(float(np.min(v))*1000.,5),hi_mm=round(float(np.max(v))*1000.,5))
def inspect(base,dest,paths):
    a,prev,meta=read(base,'qy')
    b,packed,after=read(dest,'qy')
    require(set(a)==set(b),'Object inventory')
    saved=0;details={}
    changes={prefix+face for prefix in PREFIX for face in [FACE,EDGE,PLATE]}
    require(changes<set(a),'Missing pressed clay')
    changed=set()
    for k in a:
        if prev[k].tobytes()==packed[k].tobytes():
            saved+=len(prev[k])
            continue
        require(k in changes,'Changed object '+k)
        changed.add(k)
        layer=k.replace('东次间','东南翼')
        data=b[k].astype(float)
        stats=scale(layer,data)
        if k.endswith(PLATE):
            stats.update(inspect_panels(a[k].astype(float),data,prev[k],packed[k]))
            details[k]=stats
            continue
        p=data[:,:,:3].reshape(-1,3);normal=data[:,:,3:6].reshape(-1,3)
        _,index=np.unique(p,axis=0,return_inverse=True)
        low=np.full((index.max()+1,3),np.inf)
        high=-low
        np.minimum.at(low,index.ravel(),normal)
        np.maximum.at(high,index.ravel(),normal)
        stats['normal_seam_max']=round(float(np.max(high-low)),7)
        require(stats['normal_seam_max']<1.e-5,'Sharp seam '+k)
        details[k]=stats
        if k.endswith(EDGE):
            plate=b[k.replace(EDGE,'滴水 · D')].astype(float)
            face=plate[:,:,[1,2,0]]
            vp=np.unique(p,axis=0)
            step=vp[:,0]-heights(face,vp[:,1:])
            require(step.min()<-.0003 and step.max()<.0029,'Rebate')
            stats['bead']=extents(step)
    require(changed==changes,'Expected nine edited meshes')
    for key in ('qy-s','qy-m'):
        require(meta[key]['sha256']==after[key]['sha256'],'Changed shell or M castings')
    for layer in ('d','f'):
        audit=json.loads((dest/'audit/architecture'/('qy-'+layer+'.json')).read_text())
        for key in ('coincident_triangles','degenerate_rejected','opposed_normals','uv_flat','uv_repaired'):
            require(audit[key]==0,key)
    old=[];fresh=[];inset=[];edge=[];petal=[];contact=[]
    for prefix,body,indices in zip(PREFIX,CASING,LANES):
        m=a[body].astype(float)
        obj=prefix+FACE
        for i in indices:
            outer=m[(m[:,0,11]==7)&(abs(m[:,:,1].mean(1)-i*PITCH)<.10)]
            p=np.unique(outer[:,:,:3].reshape(-1,3),axis=0)
            front=p[np.argsort(p@AXIS)[-24:]].mean(0)
            def lane(db):
                f=db[obj].astype(float)
                return f[abs(f[:,:,1].mean(1)-i*PITCH)<.10]
            source=lane(a);fit=lane(b)
            require(len(source)==266,'Unexpected early F relief')
            for tr,result in [(source,old),(fit,fresh)]:
                coords=np.unique(tr[:,:,:3].reshape(-1,3),axis=0)
                points=(coords-front)@FRAME
                radius=np.linalg.norm(points[:,:2],axis=1)
                annulus=coords[radius>.053]
                crown=annulus[((annulus-front)@AXIS)>(.0047 if result is old else .00368)]
                if result is fresh:
                    n=len(annulus)//7
                    crown=annulus[np.argsort((annulus-front)@AXIS)[-n:]]
                    require(n in (32,36,52,60) and len(annulus)==7*n and len(fit)==12*n+368,'Rim count')
                else:require(len(crown)==24,'Old ring count')
                result.append((front,crown))
            rim=fit[:12*n]
            body_tris=(fit[12*n:,:,:3]-front)@FRAME
            rim_pts=np.unique(rim[:,:,:3].reshape(-1,3),axis=0)
            inner=rim_pts[np.argsort(np.linalg.norm((rim_pts-front)@FRAME[:,:2],axis=1))[:n]]
            inset.extend((front-inner)@AXIS)
            center=body_tris[-80:]
            require(len(np.unique(center.reshape(-1,3),axis=0))==49,'Lost central boss')
            for btr in body_tris[:-80].reshape(8,-1,3,3):
                q=np.unique(btr.reshape(-1,3),axis=0)
                require(len(q)==25,'Missing petal points')
                edge.append(q[:,2].min())
                petal.append(q[:,2].max())
                # At least one point on the low inner slope of each
                # petal must be covered by positive relief of the hub.
                root=q[np.argmin(np.linalg.norm(q[:,:2],axis=1)),:2]
                contact.extend(heights(center,[root]))
    require(min(inset)>.0006 and max(edge)<-.00027,'Lost embedded foot')
    require(min(contact)>.0001,'Outside hub')
    require(len(contact)==360 and .002<min(petal)<=max(petal)<.005,'Relief')
    shots=list(cameras(paths))
    def delta(field):
        return sum(after[k][field]-meta[k][field] for k in after)
    report=dict(members=details,unchanged=saved,tri_delta=delta('triangles'),
                bytes_delta=delta('bytes'),supports={
                'rim':extents(inset),'petal':extents(edge),'peak':extents(petal),'hub_over_foot':extents(contact)})
    if shots:
        report['projections']=dict(views=len(shots),before=rate(old,shots),after=rate(fresh,shots))
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('joined',type=Path,help='Fitted north and south hips before pressing')
    p.add_argument('fitted',type=Path,help='After pressing')
    p.add_argument('stations',type=Path,nargs='*',help='Optional camera CSVs to measure projected arc error')
    p.add_argument('--output',required=True,type=Path)
    args=p.parse_args()
    report=inspect(args.joined,args.fitted,args.stations)
    args.output.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')

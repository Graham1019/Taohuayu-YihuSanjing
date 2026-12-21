"""Check the paired short tea eaves without relaxing the earlier south and wall checks."""
import numpy as np
PITCH=3.3415/14.
RADIUS=PITCH*.334
PREFIX='茶舍 · 歇山 · '
PARTS=(('西',-1,540),('东',1,541))

def require(test,note):
    if not test:
        raise ValueError(note)

def names(side):
    base=PREFIX+side
    return base+'坡 · S',base+'瓦 · 筒瓦当 · M','山檐 · '+side+'滴水 · D',base+'瓦 · D'

def local(a,sign):
    # Increasing distance to the right when seen from outside,
    # absolute rise above the eave and projection from the fascia.
    q=a[:,:,:3].astype(float)
    return np.stack([sign*(q[:,:,1]-3.176),q[:,:,2]-3.047,
                     sign*(q[:,:,0]-12.159)-4.806],axis=2)

def density(q):
    delta=np.diff(q[:,:,:3],axis=1)
    area=np.linalg.norm(np.cross(delta[:,0],delta[:,1]),axis=1)
    st=np.diff(q[:,:,6:8],axis=1)
    values=np.linalg.svd(np.linalg.solve(st,delta),compute_uv=False)
    scale=np.maximum(values[:,0],1./values[:,1])
    order=np.argsort(scale)
    p95=scale[order[np.searchsorted(np.cumsum(area[order]),area.sum()*.95)]]
    require(p95<1.16 and scale.max()<1.27,'End clay UV density')
    return dict(triangles=len(q),p95=round(float(p95),6),maximum=round(float(scale.max()),6))

def closed(mesh):
    v,ids=np.unique(mesh.reshape(-1,3),axis=0,return_inverse=True)
    tri=ids.reshape(-1,3)
    edges=np.vstack([tri[:,(0,1)],tri[:,(1,2)],tri[:,(2,0)]])
    _,counts=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    require((counts==2).all() and len(np.unique(edges,axis=0))==len(edges) and
            len(v)-len(counts)+len(tri)==2,'Open or inverted seam')
    return v

SPANS=(20,20,20,20,20,20,20,20,22,56,52,52,52,50,54,56,44,38,
       34,32,30,28,28,26,24,24,20)
AXIS=np.array((0.,.032,1.))/np.hypot(.032,1.)

def rise(i):
    x=max(0.,(abs(i)/14.-.37)/.63)
    return .417*x*x*(.28+.72*x)

def take(a,i):
    return a[abs(a[:,:,0].mean(1)-i*PITCH)<.1]

def fit_centre(points):
    projection=points@AXIS
    lip=points[projection>projection.max()-.000004]
    return lip.mean(0)-.021*AXIS,lip

def stops(arrays,side,sign,heights):
    fascia,cap,shield,sheet=names(side)
    seals=local(arrays[cap],sign)
    plates=local(arrays[shield],sign)
    axial=AXIS
    gap=[]
    contacts=[]
    spans=[]
    poses=[]
    form={}
    for i in range(-13,14):
        seal=take(seals,i)
        form[i]=seal
        v=closed(seal)
        original,lip=fit_centre(v)
        d=(v-original)@axial
        r=np.linalg.norm(v-original-d[:,None]*axial,axis=1)
        radius=r.max()
        turn=v[abs(r-radius)<.000004]
        count=len(turn)
        spans.append(count)
        levels=7 if count>34 else 6
        require(count==SPANS[i+13] and len(lip)==count and len(v)==count*levels+2,'Ring sections')
        require(.077<radius<.082 and np.linalg.norm(turn.mean(0)-axial*.012-original)<.000004,
                'Moved spindle')
        require(abs(original[0]-i*PITCH)<.000004 and abs(original[1]-.002-rise(i))<.000004
                and abs(original[2]-.067)<.00301,'Displaced end')
        if abs(i)<=4:
            require(abs(radius-RADIUS)<.000004 and abs(original[2]-.067)<.000004,'Central radius')
        require(abs(np.linalg.norm(lip-original-axial*.021,axis=1)-.934*radius).max()
                <.000004,'Changed lip')
        require(abs(d.max()-.021)<.000004 and np.min(v[:,2])<-.0015
                and abs(d[r<.000005].max()-.0151)<.000004,'Unseated back or pressed face')
        attr=arrays[cap].reshape(-1,17)
        centre=v[r<.000005]
        centre=centre[np.argmax(centre[:,2])]
        native=np.array((12.159+sign*(4.806+centre[2]),3.176+sign*centre[0],3.047+centre[1]))
        points=attr[np.linalg.norm(attr[:,:3]-native,axis=1)<.000005,6:8]
        require(len(points)==count and np.max(np.ptp(points,axis=0))<.000003,'Face UV split')
        poses.append(points[0])
    require(len(np.unique(poses,axis=0))==27,'Repeated face chart')
    for k in range(-13,13):
        j=k+.5
        plate=take(plates,j)
        v=closed(plate)
        require(abs(v[:,0].mean()-j*PITCH)<.000004 and
                abs(v[:,1].min()+.023+.39*PITCH-rise(j))<.000005,'Drip axis or point')
        require(v[:,2].min()<-.002 and v[:,2].max()<.080,'Drip return')
        for i,orientation in ((k,1.),(k+1,-1.)):
            # Probe inside the real slanted overlap, in the local plane of
            # the plate rather than the horizontal row of the central bay.
            slope=(rise(k+1)-rise(k))/PITCH
            points=[]
            for x in np.linspace(.041,.060,9):
                t=i*PITCH+orientation*x
                for z in np.linspace(-.020,-.002,6):
                    points.append((t,rise(j)+(t-j*PITCH)*slope+z))
            front=heights(plate,points)
            gap.extend(heights(form[i],points)-front)
            contacts.extend(front-heights(form[i],points,top=False))
    require(min(gap)>.002 and min(contacts)>.012,'Drip shoulder cuts through or misses a roundel')
    return dict(spans=spans,overlap_samples=len(gap),minimum_relief_mm=round(float(min(gap))*1000,5),
                minimum_insertion_mm=round(float(min(contacts))*1000,5))

def separate(arrays,heights):
    """Test the six tagged groups. Preserve all unrelated historical samples."""
    result={}
    remaining=dict(arrays)
    for side,sign,part in PARTS:
        fascia,cap,shield,roll=names(side)
        for obj in (fascia,cap,shield):
            require(obj in arrays,'Missing side clay '+obj)
            raw=arrays[obj]
            mask=raw[:,0,12]==part
            require((raw[mask,:,11]==7).all() and (raw[mask,:,12]==part).all(),
                    'Wrong side clay '+obj)
            if obj==fascia:
                q=local(raw[mask],sign)
                require(len(q)==60 and abs(q[:,:,2]).max()<.000002
                        and abs(abs(q[:,:,0]).max()-3.3415)<.000004
                        and abs(q[:,:,1].min()+.129)<.000003 and abs(q[:,:,1].max()-.417)<.000003,
                        'Changed edge band')
                remaining[obj]=raw[~mask]
            else:
                require(mask.all(),'Mixed seal part '+obj)
                del remaining[obj]
            result[obj]=dict(part=part,**density(raw[mask].astype(float)))
        result[side]=stops(arrays,side,sign,heights)
    if any(flutes(side) in arrays for side,_,_ in PARTS):
        for side,sign,part in PARTS:
            require(flutes(side) in arrays,'Unpaired gable repairs')
            result[flutes(side)]=turn_detail(arrays,side,sign,heights)
            del remaining[flutes(side)]
            sheet=names(side)[3]
            remaining[sheet]=remaining[sheet][remaining[sheet][:,0,12]!=542]
    for name,q in remaining.items():
        require((q[:,:,12]<537).all(),'Unexpected tea eave part '+name)
    return remaining,result

def flutes(side):
    return '山檐 · '+side+'搭口 · F'

def surface(q):
    """One oriented sheet, with one continuous open boundary."""
    v,ids=np.unique(q[:,:,:3].reshape(-1,3),axis=0,return_inverse=True)
    f=ids.reshape(-1,3)
    e=np.vstack([f[:,(0,1)],f[:,(1,2)],f[:,(2,0)]])
    pairs,counts=np.unique(np.sort(e,axis=1),axis=0,return_counts=True)
    border=pairs[counts==1]
    border_vertices,degree=np.unique(border,return_counts=True)
    require(counts.max()==2 and len(np.unique(e,axis=0))==len(e) and
            len(v)-len(counts)+len(f)==1 and np.all(degree==2),'Open or non-manifold fold')
    adjacent=[set() for _ in v]
    for a,b in pairs:
        adjacent[a].add(b)
        adjacent[b].add(a)
    reached={0}
    work=[0]
    while work:
        todo=adjacent[work.pop()]-reached
        reached.update(todo)
        work.extend(todo)
    require(len(reached)==len(v) and len(border_vertices)>2,'Disconnected fold')
    return v,v[border]

def clearance(q,edges):
    """Minimise D minus F at both ends of each edge segment inside each D triangle."""
    a=q[:,0]
    b,c=(q[:,j]-a for j in (1,2))
    det=b[:,0]*c[:,1]-b[:,1]*c[:,0]
    require(abs(det).min()>1.e-10,'Vertical roll side')
    x=edges[:,:,None,:]-a
    u=(x[:,:,:,0]*c[:,1]-x[:,:,:,1]*c[:,0])/det
    v=(b[:,0]*x[:,:,:,1]-b[:,1]*x[:,:,:,0])/det
    bary=np.stack((u,v,1.-u-v),axis=-1)
    start=bary[:,0]
    diff=bary[:,1]-start
    # Coordinates are linear in the edge parameter. Intersect the
    # interval where all three barycentric coordinates are nonnegative.
    cut=-start/np.where(abs(diff)>1.e-10,diff,1.)
    lo=np.maximum(0.,np.where(diff>1.e-10,cut,0.).max(2))
    hi=np.minimum(1.,np.where(diff< -1.e-10,cut,1.).min(2))
    parallel=((abs(diff)<=1.e-10)&(start< -1.e-7)).any(2)
    on=(hi>lo+1.e-9)&(~parallel)
    require((np.where(on,hi-lo,0.).sum(1)>.9999).all(),'No continuous support')
    z=u*b[:,2]+v*c[:,2]-x[:,:,:,2]
    gap=z[:,0]+(z[:,1]-z[:,0])*np.where(z[:,0]<z[:,1],lo,hi)
    return float(gap[on].min())

def turn_detail(arrays,side,sign,heights):
    """Measure F returns on the real D triangles and test D under the M lip."""
    _,cap,_,sheet=names(side)
    d=arrays[sheet]
    d=d[d[:,0,11]==7].astype(float)
    raw=arrays[flutes(side)].astype(float)
    covered=d[d[:,0,12]==542]
    require((raw[:,:,11]==7).all() and (raw[:,:,12]==542).all() and
            (covered[:,:,12]==542).all() and (d[d[:,0,12]!=542,:,12]==-1).all()
            and len(covered)==(1735 if sign<0 else 1695),'Unexpected folded clay')
    marked=np.concatenate((covered,raw))
    surface_normal=np.cross(marked[:,1,:3]-marked[:,0,:3],marked[:,2,:3]-marked[:,0,:3])
    surface_normal/=np.linalg.norm(surface_normal,axis=1)[:,None]
    alignment=(surface_normal[:,None,:]*marked[:,:,3:6]).sum(2)
    require(surface_normal[:,2].min()>.13 and alignment.min()>.84,
            'Reversed side roll or unsafe facing')
    for q in (d,raw):
        require((np.linalg.det(np.diff(q[:,:,6:8],axis=1))<0.).all()
                and (q[:,:,5]>.1).all(),'Fold direction or shading')
    require(len(raw)==(3600 if sign<0 else 3504),'Unexpected overlap inventory')
    seals=local(arrays[cap],sign)
    rolls=local(d,sign)
    shoulders=[]
    for i in range(-13,14):
        roll=take(rolls,i)
        surface(roll)
        end=take(seals,i)
        pts=np.unique(end.reshape(-1,3),axis=0)
        centre,lip=fit_centre(pts)
        radius=np.linalg.norm(lip-AXIS*.021-centre,axis=1).mean()/.934
        # The polygonal inner radius gives a conservative minimum
        # around the entire roll at the back closure of the seal.
        v=roll-centre
        w=np.roll(v,-1,axis=1)
        a,b=v@AXIS+.071,w@AXIS+.071
        cross=a*b<0.
        t=(a[cross]/(a[cross]-b[cross]))[:,None]
        section=v[cross]+(w[cross]-v[cross])*t+AXIS*.071
        require(len(section)==40,'Missing leading half-cylinder')
        shoulders.append(.952*radius*np.cos(np.pi/len(lip))
                         -np.linalg.norm(section,axis=1).max())
    require(min(shoulders)>.001,'Roll protrudes through the round seat')
    w=np.linspace(0.,1.,17)
    interp=np.column_stack((w,1.-w))
    samples=[]
    worst=[]
    crest=[]
    for patch in raw.reshape(-1,48,3,17):
        p,edges=surface(patch)
        require(len(p)==36 and len(edges)==22,'Changed fold')
        strip=d[abs(d[:,:,1].mean(1)-p[:,1].mean())<.114,:,:3]
        pts=(interp@edges).reshape(-1,3)
        samples.extend(heights(strip,pts[:,:2])-pts[:,2])
        worst.append(clearance(strip,edges))
        crest.append((p[:,2]-heights(strip,p[:,:2])).max())
    require(min(worst)>.0001 and min(samples)>.0001,'Unseated overlap')
    require(max(abs(np.array(crest)-.0074))<.000005,'Changed crest height')
    return dict(**density(raw),folds=len(crest),samples=len(samples),
                tagged_part=542,tagged_roll_triangles=len(covered),
                minimum_face_up=round(float(surface_normal[:,2].min()),6),
                minimum_normal_alignment=round(float(alignment.min()),6),
                minimum_sample_mm=round(1000.*float(min(samples)),5),
                minimum_seat_mm=round(1000.*min(worst),5),
                minimum_collar_mm=round(1000.*float(min(shoulders)),5),
                maximum_lift_mm=round(1000.*float(max(crest)),5))

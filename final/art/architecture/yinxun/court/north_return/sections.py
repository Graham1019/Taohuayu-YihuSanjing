"""Check only the exact lower north tile objects, separately from the three east runs."""
import numpy as np

def require(ok,note):
    if not ok:raise ValueError(note)

OLD='下檐 · 北瓦 · '
PREFIX='北返 · 下檐 · '
M=OLD+'M'
D=OLD+'D'
ROLL=PREFIX+'筒瓦 · D'
PAN=PREFIX+'板瓦 · D'
PLATE=PREFIX+'滴水 · D'
BEAD=PREFIX+'滴水下沿 · F'
FACE=PREFIX+'勾头收口 · F'
P=.2315
AX=np.array((0.,1.,.032))/np.hypot(1.,.032)
ALONG=np.array((-1.,0.,0.))
FRAME=np.column_stack((ALONG,np.cross(AX,ALONG),AX))
SCHEME={ROLL:537,PAN:538,PLATE:539,BEAD:539,FACE:539}
LABELS=('coincident_triangles','degenerate_rejected','opposed_normals','uv_flat','uv_repaired')

def measure(q):
    d=np.diff(q[:,:,:3],axis=1)
    wt=np.linalg.norm(np.cross(d[:,0],d[:,1]),axis=1)*.5
    st=np.diff(q[:,:,6:8],axis=1)
    tang=np.linalg.solve(st,d);x,y=np.linalg.svd(tang,compute_uv=False).T
    f=np.maximum(x,1/y)
    m=np.argsort(f)
    pct=lambda t:float(f[m[np.searchsorted(np.cumsum(wt[m]),wt.sum()*t)]])
    return dict(median=pct(.5),p95=pct(.95),p99=pct(.99),max=float(f.max()),
                p135=float(wt[f>1.35].sum()/wt.sum()*100),inverted=int(sum(np.linalg.det(st)>0)),
                advance_pct=float(wt[-tang[:,0,1]/np.linalg.norm(tang[:,0],axis=1)>.5].sum()/wt.sum()*100))

def material(arrays):
    require(set(SCHEME).issubset(arrays) and M in arrays,'Incomplete north return')
    require(not any(n in arrays for n in (OLD+'F',OLD+'筒瓦当 · M',OLD+'筒瓦当 · F')),'Old tile stock')
    require({n for n in arrays if n.startswith(PREFIX)}==set(SCHEME),'New roof inventory')
    members={}
    for name,part in {M:539,**SCHEME}.items():
        q=arrays[name]
        if name==M:q=q[q[:,0,11]==7]
        require((q[:,:,12]==part).all() and (q[:,:,11]==7).all(),'Unexpected part '+name)
        stats=measure(q)
        if name in (PAN,ROLL):
            require(stats['inverted']==0 and stats['advance_pct']>91.,'Course orientation '+name)
            pts=q[:,:,[0,1,2,6,7]].reshape(-1,5)
            require(len(np.unique(pts[:,:3],axis=0))==len(np.unique(pts,axis=0)),'Lane chart split '+name)
        else:
            for key in ('advance_pct','inverted'):del stats[key]
        if name in (FACE,BEAD):
            p=q[:,:,:3].reshape(-1,3)
            _,ix=np.unique(p,axis=0,return_inverse=True)
            low=np.full((ix.max()+1,3),np.inf)
            high=-low
            normals=q[:,:,3:6].reshape(-1,3)
            np.minimum.at(low,ix.ravel(),normals)
            np.maximum.at(high,ix.ravel(),normals)
            stats['normal_seam']=float(np.max(high-low))
            require(stats['normal_seam']<1e-5,'Sharp mould edge')
        require(stats['p95']<1.30,'UV density '+name)
        members[name]=dict(part=part,triangles=len(q),**stats)
    for name,q in arrays.items():
        if name!=M and name not in SCHEME:
            require(not np.any(np.isin(q[:,:,12],[537,538,539])),'Part leak '+name)
    return members

def group(q,i):
    return q[abs(q[:,:,0].mean(1)-i*P)<.103]

def extents(v):
    return dict(lo_mm=round(float(np.min(v))*1000.,5),hi_mm=round(float(np.max(v))*1000.,5))

def ring(mesh,i,rows):
    p=group(mesh,i)
    v=np.unique(p[:,:,:3].reshape(-1,3),axis=0)
    step=len(v)//rows
    require(step in ((14,) if rows==3 else (24,28,36)) and step*rows==len(v),'Gauge tessellation')
    turn=v[np.argsort(v@AX)[step:2*step]]
    c=turn.mean(0)
    r=np.linalg.norm(turn-c,axis=1).mean()
    return c-.014*AX,r,step

def outlets(after,heights):
    lip=[];levels=[];support=[];clear=[]
    for j in range(-19,19):
        i=j+.5
        plate=group(after[PLATE],i)
        bead=group(after[BEAD],i)
        require(len(plate)==192 and len(bead)==192,'Drip count')
        require(len(np.unique(plate[:,:,:3].reshape(-1,3),axis=0))==98,'Plate supports')
        points=np.unique(bead[:,:,:3].reshape(-1,3),axis=0)
        lip.extend(points[:,1]-heights(plate[:,:,[0,2,1]],points[:,[0,2]]))
        slab=group(after[PAN],i)
        probes=(.02,.08,.13)
        trough=heights(slab,[(P*i,5.242-u) for u in probes])
        crests=[heights(group(after[ROLL],k),[(P*k,5.242-u) for u in probes]) for k in [j,j+1]]
        levels.extend(.5*(crests[0]+crests[1])-trough)
        mouth=slab.reshape(-1,17)
        mouth=mouth[mouth[:,6]<1e-6,:3]
        support.extend(heights(plate,mouth[:,:2])-mouth[:,2])
        # Bed must stay below the runnel on either shoulder. Test both
        # flanks and the centreline, including the first rising courses.
        samples=[(P*i+x,5.242-u) for u in (.002,.025,.055,.1,.13,.2) for x in (-.038,-.02,0.,.02,.038)]
        clear.extend(heights(slab,samples)-heights(after['下檐 · 北坡 · S'],samples))
    require(min(lip)<-.0003 and max(lip)<.0029,'Bead')
    require(.039<min(levels) and max(levels)<.11,'Depth across adjoining rolls')
    require(.004<min(support) and max(support)<.007,'Open pan toe')
    require(min(clear)>.0004,'Buried channel')
    return dict(drips=38,bead=extents(lip),channel_samples=len(levels),
      mean_crest_to_bottom=extents(levels),toe_insertion=extents(support),bed_samples=len(clear),bed_gap=extents(clear))

def separate(arrays,heights=None):
    """Send an unmodified historical stage through the original checks.
    On this stage keep every member outside the five purpose-built
    objects, including the original timber of the mixed M object.
    """
    if not any(k.startswith(PREFIX) or (v[:,:,12]>=537).any() for k,v in arrays.items()):
        return arrays,None
    stats=material({k:(v.astype(float) if k in SCHEME or k==M else v) for k,v in arrays.items()})
    if heights is not None:
        require(len(arrays[D])==858 and (arrays[D][:,:,11]==6).all(),'Rafter ends')
        check={k:arrays[k].astype(float) for k in (*SCHEME,'下檐 · 北坡 · S')}
        stats['outlets']=outlets(check,heights)
        if __package__:
            from .contours import roof
        else:
            from contours import roof
        check[M]=arrays[M].astype(float)
        stats['contours']=roof(check,heights)
    q=arrays[M]
    require((q[:,0,11]==7).sum()==7398 and
            (q[q[:,0,11]!=7,:,12]<500).all(),'Unexpected mixed north timber')
    rest={k:v for k,v in arrays.items() if k not in SCHEME and k!=M}
    wood=q[q[:,0,11]!=7]
    if len(wood):rest[M]=wood
    return rest,stats

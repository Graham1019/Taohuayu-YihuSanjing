"""Check the two planed timber seats against both unchanged sloping roofs."""
from pathlib import Path
import sys, json, hashlib
sys.dont_write_bytecode = True
ART = Path('final/art/architecture').resolve()
sys.path[:0] = [str(ART/'yinxun/court'), str(ART)]
import numpy as np
import registration as reg
from verify_court import read, heights, require

def timber(side, layer):
    return '茶舍 · '+side+'柱枋 · '+layer

def roof(side):
    return '茶舍 · 歇山 · '+side+'坡 · S'

def section(q):
    # One eight-point profile at each end; check both caps are closed.
    v,ids = np.unique(q[:,:,:3].reshape(-1,3), axis=0, return_inverse=True)
    faces = ids.reshape(-1,3)
    e = np.vstack([faces[:,pair] for pair in ([0,1],[1,2],[2,0])])
    pairs,counts = np.unique(np.sort(e,axis=1),axis=0,return_counts=True)
    require(len(v)==16 and len(pairs)==42 and (counts==2).all(),'Open timber')
    require(len(np.unique(e,axis=0))==84,'Inconsistent grain face')
    return v

def inspect(a,b,bed,side,layer):
    # The measured profile has a broad upper bevel returning to a
    # rectangular underside. Only the outboard high pair at each end moves.
    post = section(b)
    original = section(a)
    require(np.array_equal(post[:,:2],original[:,:2]),'Changed seat footprint')
    dy = original[:,2]-post[:,2]
    delta = .010 if layer=='M' else .0235
    cut = dy>1.e-6
    outward = 1 if side=='东' else -1
    require(cut.sum()==4 and np.max(abs(dy[cut]-delta))<1.e-6 and (dy[~cut]==0).all(),'Shoulder depth')
    require((outward*(post[cut,0]-post[:,0].mean())>.04).all(),'Inner shoulder moved')
    require(np.min(original[cut,2])>np.max(original[:,2])-.010,'Moved lower attachment')
    require(np.array_equal(a[:,:,8:13],b[:,:,8:13]) and
            (b[:,:,11]==5).all() and (b[:,:,12]==-1).all(),'Finish changed')
    st = np.diff(b[:,:,6:8],axis=1)
    transform = np.linalg.solve(st,np.diff(b[:,:,:3],axis=1))
    scale = np.linalg.svd(transform,compute_uv=False)
    require(abs(scale-1).max()<.00003, 'Nonmetric UV')
    # Include all shoulder breakpoints, both bevels and the sloping
    # bed's cross-sections over this block. Check the entire width.
    xx,yy = post[:,0],post[:,1]
    near = bed[(bed[:,:,0].min(1)<=xx.max()) & (bed[:,:,0].max(1)>=xx.min()) &
               (bed[:,:,1].min(1)<=yy.max()) & (bed[:,:,1].max(1)>=yy.min())]
    x = np.unique(np.r_[xx,near[:,:,0].ravel(),np.linspace(xx.min(),xx.max(),33)])
    points = [(u,v) for u in x if xx.min()<=u<=xx.max() for v in np.linspace(yy.min(),yy.max(),17)]
    surface = heights(near,points)
    low = (surface-heights(a,points)).min()
    high = (surface-heights(b,points)).min()
    require(low<-.001 and high>.0045,'Timber crosses tile')
    return dict(probes=len(points),moved_vertices=int(cut.sum()),removed_mm=1000*delta,
                min_gap_before_mm=round(float(low)*1000,5),min_gap_after_mm=round(float(high)*1000,5),
                uv_singular_values=[float(scale.min()),float(scale.max())])

def rays(objects):
    """Reproject two offending pixel centres in the 1920×1080 return-shadow view."""
    origin = np.array(reg.local((-1694.,902.,18.75),reg.TERRACE_ANGLE,reg.TERRACE))
    aim = np.array(reg.local((-1694.5544229,898.0161783,5.776),reg.TERRACE_ANGLE,reg.TERRACE))
    forward = aim-origin
    forward /= np.linalg.norm(forward)
    right = np.cross(forward,[0,0,1])
    right /= np.linalg.norm(right)
    f = 540./np.tan(np.deg2rad(14.5))
    matrix = np.column_stack((right,np.cross(right,forward),forward))
    meshes = [roof('西'),'茶舍 · 歇山 · 西瓦 · D',timber('西','M'),timber('西','D')]
    q = np.vstack([objects[k][:,:,:3].astype(float) for k in meshes])
    ends = np.cumsum([len(objects[k]) for k in meshes])
    screen = (q-origin) @ matrix
    screen[:,:,:2] = np.array((960.,540.))+screen[:,:,:2]*[f,-f]/screen[:,:,2:]
    a = screen[:,0,:2]
    v,w = screen[:,1,:2]-a, screen[:,2,:2]-a
    det = v[:,0]*w[:,1]-v[:,1]*w[:,0]
    valid = abs(det)>1.e-8
    det[~valid] = 1.
    out = {}
    for x,y in ((288,423),(288,449)):
        t = [x+.5,y+.5]-a
        i,j = (t[:,0]*w[:,1]-t[:,1]*w[:,0])/det, (v[:,0]*t[:,1]-v[:,1]*t[:,0])/det
        mask = valid & (i>=0) & (j>=0) & (i+j<=1)
        ids = np.where(mask)[0]
        bary = np.stack([1.-i-j,i,j],axis=1)[ids]
        depth = 1./np.sum(bary/screen[ids,:,2],axis=1)
        require(len(depth)>0 and min(depth)>.26,'Missing roof')
        out[f'{x},{y}'] = meshes[np.searchsorted(ends,ids[np.argmin(depth)],side='right')]
    return out

def main(base,after):
    source,old,pre = read(base,'quay')
    final,new,post = read(after,'quay')
    sha = hashlib.sha256((after/'QuyuanTerrace.blend').read_bytes()).hexdigest()
    require(source.keys()==final.keys(),'Changed stock')
    for key,stats in post.items():
        audit = json.loads((after/'audit/architecture'/(key+'.json')).read_text())
        require(audit['source_sha256']==sha and audit['sha256']==stats['sha256'],'Stale receipt')
        require(not any(audit[k] for k in ('coincident_triangles','degenerate_rejected',
                           'opposed_normals','uv_flat','uv_repaired')),'Mesh warning')
        for prop in ('bytes','triangles','vertices'):
            require(pre[key][prop]==stats[prop],'Changed budget')
        if key in ('quay-s','quay-f'):
            require(pre[key]['sha256']==stats['sha256'],'Changed unaffected layer')
    before,now = rays(source),rays(final)
    require(set(before.values())=={timber('西','D')} and set(now.values())=={roof('西')},'Uncorrected pixel')
    allowed = {timber(side,k):(side,k) for side in '东西' for k in 'MD'}
    checks = {}
    diff = total = 0
    for name,a in old.items():
        b = new[name]
        require(a.shape==b.shape, 'Inventory '+name)
        if name in allowed:
            side,level = allowed[name]
            checks[name] = inspect(source[name][-28:].astype(float),final[name][-28:].astype(float),
                                   final[roof(side)].astype(float),side,level)
            require(a[:-28].tobytes()==b[:-28].tobytes(),'Altered neighbouring console')
        else:
            require(a.tobytes()==b.tobytes(),'Unrelated change '+name)
        diff += sum(x.tobytes()!=y.tobytes() for x,y in zip(a,b))
        total += len(a)
    require(len(checks)==4 and diff==56 and total==217054,'Unexpected local delta')
    contacts = {}
    for side in '东西':
        pad,cap = [final[timber(side,k)][-28:].astype(float) for k in 'MD']
        xy = [(12.159+s*(1 if side=='东' else -1),y)
              for s in np.linspace(4.336,4.39,13) for y in np.linspace(3.09,3.26,11)]
        upper = heights(pad,xy)
        cover = heights(cap,xy)
        overlap = upper-heights(cap,xy,top=False)
        require(overlap.min()>.01 and min(cover-upper)>.001,'Unseated joint')
        contacts[side] = dict(probes=len(xy),min_overlap_mm=float(overlap.min()*1000),
                              min_cover_mm=float((cover-upper).min()*1000))
    report = dict(triangles=total,bitwise_unchanged_packed_triangles=total-diff,
                  changed_packed_triangles=diff,blocks=checks,contacts=contacts,
                  shadow_before=before,shadow_after=now,layers=post)
    (after/'tea-seat.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(report,ensure_ascii=False))

if __name__=='__main__':
    main(*(Path(p) for p in sys.argv[1:]))

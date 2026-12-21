"""Check the two gables against the previous timber repair and all four roof flanks."""
import hashlib, json, sys
from pathlib import Path
sys.dont_write_bytecode = True
ART = Path('final/art/architecture').resolve()
sys.path[:0] = [str(ART/'yinxun/court'), str(ART)]
import numpy as np
import registration as reg
from verify_court import read, heights, require

def slope(side, layer='S'):
    return '茶舍 · 歇山 · '+side+'坡 · '+layer

def extents(v):
    return [round(float(x)*1000,6) for x in (np.min(v),np.max(v))]

def wall(q):
    # This wall is the only lime object in each gable S mesh. It is a
    # closed prism with a fixed sill and two sloping eight-section flanks.
    mesh = q[q[:,0,11]==8].astype(float)
    require(len(mesh)==72 and (mesh[:,:,11]==8).all(),'Unexpected lime inventory')
    vertices,ids = np.unique(mesh[:,:,:3].reshape(-1,3),axis=0,return_inverse=True)
    ids = ids.reshape(-1,3)
    directed = np.vstack([ids[:,pair] for pair in ([0,1],[1,2],[2,0])])
    edges,counts = np.unique(np.sort(directed,axis=1),axis=0,return_counts=True)
    require(len(vertices)==38 and len(edges)==108 and (counts==2).all(),'Unclosed gable')
    require(len(np.unique(directed,axis=0))==216,'Winding')
    return mesh

def inspect(a,b,side):
    old = wall(a[slope(side)])
    new = wall(b[slope(side)])
    hold = [0,1,6,8,9,10,11,12]
    require(np.array_equal(old[:,:,hold],new[:,:,hold]),'Changed sill, grain or finish')
    require(np.abs(old[:,:,3:6]-new[:,:,3:6]).max()<.000001,'Changed lime normals')
    high = old[:,:,2]>3.49
    moving = np.unique(old[high,:3],axis=0)
    require(len(moving)==34 and abs(moving[:,2].max()-4.814)<.000004,'Crown inventory')
    require(np.max(abs(old[:,:,2]-new[:,:,2]-.008*high))<.000001,'Changed vertical set')
    st = np.diff(new[:,:,6:8],axis=1)
    scale = np.linalg.svd(np.linalg.solve(st,np.diff(new[:,:,:3],axis=1)),compute_uv=False)
    require(abs(scale-1).max()<.0001,'Lime chart')
    require(np.array_equal(np.sign(np.linalg.det(st)),
                          np.sign(np.linalg.det(np.diff(old[:,:,6:8],axis=1)))),'Chart orientation')
    report = dict(top_vertices=len(moving),uv_scale=[float(scale.min()),float(scale.max())])
    # The support sheets have precisely the same eight slope stations
    # as the plaster head. Probe corners, edge midpoints and interiors.
    w = np.asarray([(i,j,4-i-j) for i in range(5) for j in range(5-i)],float)*.25
    for face,sign in [('南',-1),('北',1)]:
        def probes(mesh):
            mask = (mesh[:,:,5].min(1)>.6) & (sign*(mesh[:,:,1].mean(1)-3.176)>0.)
            require(mask.sum()==16,'Flank')
            return (w @ mesh[mask,:,:3]).reshape(-1,3)
        p,q = probes(old),probes(new)
        bed = b[slope(face)].astype(float)
        lining = b[slope(face,'M')].astype(float)
        z = heights(bed,p[:,:2])
        original = z-p[:,2]
        gap = z-q[:,2]
        seat = q[:,2]-heights(lining,q[:,:2])
        require(abs(original).max()<.000002,'Unexpected earlier gable')
        require(abs(gap-.008).max()<.000002 and abs(seat-.121).max()<.000003,'Loose wall return')
        report[face] = dict(samples=len(z),original_gap_mm=extents(original),
                            roof_gap_mm=extents(gap),soffit_overlap_mm=extents(seat))
    return report

def quarter(objs):
    """Depth separation at previously coplanar return-quarter pixel centres."""
    def local(x,z,y):
        return np.array(reg.local((x,-y,z),reg.TERRACE_ANGLE,reg.TERRACE))
    eye = local(-1684.,11.7,-903.)
    d = local(-1694.5544229,5.776,-898.0161783)-eye
    d /= np.linalg.norm(d)
    right = np.cross(d,[0.,0.,1.])
    right /= np.linalg.norm(right)
    focal = 540./np.tan(np.deg2rad(18.))
    camera = np.column_stack((right,np.cross(right,d),d))
    def depth(mesh,points):
        s = (mesh[:,:,:3]-eye) @ camera
        s[:,:,:2] = [960.,540.]+s[:,:,:2]*[focal,-focal]/s[:,:,2:]
        a = s[:,0,:2]
        v = s[:,1,:2]-a
        r = s[:,2,:2]-a
        det = v[:,0]*r[:,1]-v[:,1]*r[:,0]
        valid = abs(det)>1.e-9
        det[~valid] = 1.
        out = []
        for x,y in points:
            t = [x+.5,y+.5]-a
            i,j = (t[:,0]*r[:,1]-t[:,1]*r[:,0])/det,(v[:,0]*t[:,1]-v[:,1]*t[:,0])/det
            hit = valid & (i>=0) & (j>=0) & (i+j<=1)
            require(hit.any(),'Projection lost gable')
            z = 1./np.sum(np.stack([1.-i-j,i,j],axis=1)[hit]/s[hit,:,2],axis=1)
            out.append(z.min())
        return np.array(out)
    points = [(149,974),(156,980),(158,988),(160,990),(168,996),(190,1020),(218,1042),(240,1068)]
    bed = objs[slope('北')].astype(float)
    gap = depth(wall(objs[slope('西')]),points)-depth(bed,points)
    return gap

def main(base,dest):
    before,old,pre = read(base,'quay')
    after,new,post = read(dest,'quay')
    master = hashlib.sha256((dest/'QuyuanTerrace.blend').read_bytes()).hexdigest()
    require(before.keys()==after.keys(),'Changed inventory')
    for key,data in post.items():
        audit = json.loads((dest/'audit/architecture'/(key+'.json')).read_text())
        require(audit['source_sha256']==master and audit['sha256']==data['sha256'],'Stale receipt')
        require(not any(audit[k] for k in ('coincident_triangles','degenerate_rejected',
                                          'opposed_normals','uv_flat','uv_repaired')),'Mesh issue')
        require(all(data[k]==pre[key][k] for k in ('triangles','vertices','bytes')),'Changed counts')
        if key!='quay-s':
            require(data['sha256']==pre[key]['sha256'],'Changed M, D or F')
    allowed = [slope('东'),slope('西')]
    total = changed = 0
    for k,u in old.items():
        v = new[k]
        require(u.shape==v.shape,'Changed allocation')
        total += len(u)
        if k not in allowed:
            require(u.tobytes()==v.tobytes(),'Unrelated change '+k)
            continue
        lime = u['k'][:,0]==8
        require(np.array_equal(lime,v['k'][:,0]==8) and u[~lime].tobytes()==v[~lime].tobytes(),
                'Changed bed or fascia')
        different = sum(x.tobytes()!=y.tobytes() for x,y in zip(u,v))
        require(different==70,'Unexpected affected count')
        changed += different
    require(total==217054 and changed==140,'Unexpected total')
    results = {k:inspect(before,after,k) for k in '东西'}
    pre_gap,post_gap = quarter(before),quarter(after)
    require(abs(pre_gap).max()<.000002 and post_gap.min()>.006,'Coplanar render surface')
    report = dict(triangles=total,changed_packed_triangles=changed,
                  unchanged_packed_triangles=total-changed,walls=results,
                  quarter=dict(samples=len(post_gap),before_depth_delta_mm=extents(pre_gap),
                               after_depth_delta_mm=extents(post_gap)),layers=post)
    (dest/'gable-edge.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(report,ensure_ascii=False))

if __name__=='__main__':
    main(*(Path(p) for p in sys.argv[1:]))

"""Keep the fitted heads and prove exactly which old course controls survived."""
from pathlib import Path
import hashlib,json,sys
sys.dont_write_bytecode=True
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(ART/'yinxun/court'),str(ART)]
import numpy as np
from verify_court import read,heights
from guard import PARTS,names,PREFIX,local,require,PITCH,turn_detail,flutes

def common(a,b):
    def opaque(t):
        return np.ascontiguousarray(t).view(np.dtype(('V',t.dtype.itemsize*t.shape[1]))).ravel()
    return len(np.intersect1d(opaque(a),opaque(b)))

def courses(before,after,old,new,side,sign):
    sheet=names(side)[3]
    source=PREFIX+side+'瓦 · F'
    lip=flutes(side)
    details=turn_detail(after,side,sign,heights)
    # The original stamp sequence runs downslope to upslope. An original
    # lip is 50 mm long, with its raised station 7 mm from the lower edge.
    v=local(before[source],sign).reshape(-1,36,3)
    u=local(after[lip],sign).reshape(-1,144,3)
    depth=.007-v[:,:,2].max(1)
    lane=np.rint(v[:,:,0].mean(1)/PITCH).astype(int)
    front=depth<.14
    selected=front|((abs(lane)<=4)&(depth<=.82))|((lane>=-2)&(lane<=0)&(depth<=1.45))
    require(selected.sum()==len(u) and sorted(lane[front])==list(range(-13,14)),'Edit area')
    require(abs(.007-u[:,:,2].max(1)-depth[selected]).max()<.000004
            and abs(u[:,:,2].min(1)+.043+depth[selected]).max()<.000004
            and abs(u[:,:,0].mean(1)-lane[selected]*PITCH).max()<.001,'Displaced lip')
    finish=before[source].reshape(-1,12,3,17)[selected,0,0,8:12]
    require((after[lip].reshape(-1,48,3,17)[:,:,:,8:12]==finish[:,None,None,:]).all() and
            (before[source][:,:,12]==-1).all() and (after[lip][:,:,12]==542).all(),
            'Changed colour or tag')
    kept=old[source].reshape(-1,12,3)[~selected]
    require(kept.tobytes()==new[source].tobytes(),'Moved hidden overlaps')
    # Keep all original course vertices and UVs, including the six
    # controls inside the seat. Triangles may change around new midpoints.
    points=[]
    for data in (before,after):
        q=data[sheet]
        clay=q[q[:,0,11]==7]
        points.append(np.unique(clay[:,:,[0,1,2,6,7]].reshape(-1,5),axis=0))
    a,b=points
    require(common(a,b)==len(a)==1266 and len(b)==(1741 if sign<0 else 1731),
            'Lost roll control or old chart')
    # The mixed D object also contains older fired clay and timber.
    # Only faces using a new arc midpoint may share the one-sided test.
    previous={tuple(v) for v in before[sheet][:,:,:3].reshape(-1,3)}
    tagged=np.array([any(tuple(p) not in previous for p in tri) for tri in after[sheet][:,:,:3]])
    require(np.array_equal(tagged,after[sheet][:,0,12]==542),'Changed D tag extent')
    other=lambda data: data[sheet][data[sheet]['k'][:,0]!=7]
    require(len(other(old))==594 and other(old).tobytes()==other(new).tobytes(),'Rafter cut')
    unmodified=common(old[sheet],new[sheet])
    require(unmodified==(1294 if sign<0 else 1314),'Changed rear course')
    details.update(retained_roll_controls=len(a),inserted_arc_points=len(b)-len(a),
                   retained_roll_and_rafter_triangles=unmodified,
                   retained_lip_triangles=len(new[source]))
    return details,unmodified+len(new[source])
def compare(source,dest):
    before,old,start=read(source,'quay')
    after,new,finish=read(dest,'quay')
    sha=hashlib.sha256((dest/'QuyuanTerrace.blend').read_bytes()).hexdigest()
    require(len(before)==131 and set(before)<=set(after) and
            set(after)-set(before)=={flutes(side) for side,_,_ in PARTS},'Changed objects')
    for key,layer in finish.items():
        rec=json.loads((dest/'audit/architecture'/(key+'.json')).read_text())
        require(rec['source_sha256']==sha and rec['sha256']==layer['sha256'],'Stale receipt')
        require(not any(rec[k] for k in ('coincident_triangles','degenerate_rejected',
            'opposed_normals','uv_flat','uv_repaired')),'Mesh issue')
        if key in ('quay-s','quay-m'):require(layer==start[key],'Changed lower layer')
    expected={PREFIX+side+'瓦 · '+k for side,_,_ in PARTS for k in ('D','F')}
    kept=0
    for key,t in old.items():
        if key in expected:continue
        require(t.tobytes()==new[key].tobytes(),'Changed neighbour '+key)
        kept+=len(t)
    results={}
    for side,sign,part in PARTS:
        results[side],extra=courses(before,after,old,new,side,sign)
        kept+=extra
    def size(d,k):
        return sum(v[k] for v in d.values())
    require(kept==241666 and size(start,'triangles')==245702 and size(finish,'triangles')==252620,
            'Wrong inventory')
    return dict(unchanged_packed_triangles=kept,previous_triangles=size(start,'triangles'),
                triangles=size(finish,'triangles'),added_bytes=size(finish,'bytes')-size(start,'bytes'),
                details=results,layers=finish)

def run(src,dst):
    report=compare(src,dst)
    if (dst.parent/'contacts.json').is_file() and (src.parent/'contacts.json').is_file():
        old,new=[json.loads((p.parent/'contacts.json').read_text()) for p in (src,dst)]
        key='QuyuanTerrace.blend'
        require(new[key].pop('objects')==133 and old[key].pop('objects')==131,'Object counts')
        require(new[key].pop('triangles')==report['triangles'] and
                old[key].pop('triangles')==report['previous_triangles'],'Triangle counts')
        require(old==new,'Proxies, lighting or visibility changed')
    (dst/'side-courses.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(report,ensure_ascii=False))
if __name__=='__main__':
    run(*(Path(p) for p in sys.argv[1:]))

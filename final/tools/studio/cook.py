"""Convert blender WLX arrays to compact, portable indexed meshes. Requires NumPy."""
import sys,json,struct,zlib,hashlib,argparse
from pathlib import Path
import numpy as np
format_v1=np.dtype([('p','<f4',3),('n','<i2',3),('k','u1'),('reserved','u1'),
    ('uv','<f4',2),('c','u1',4),('part','<f4'),('t','i1',4)])
assert format_v1.itemsize==40
def unit(a):
    return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1.e-25)
def native(a):
    out=a[:,[0,2,1]].copy();out[:,2]*=-1;return out
def tangent_basis(n,p,uv,src):
    e=p.reshape(-1,3,3); st=uv.reshape(-1,3,2)
    v=e[:,1:]-e[:,:1]; d=st[:,1:]-st[:,:1]
    det=d[:,0,0]*d[:,1,1]-d[:,0,1]*d[:,1,0]
    direction=np.sign(det[:,None])
    t=(v[:,0]*d[:,1,1:]-v[:,1]*d[:,0,1:])*direction
    b=(v[:,1]*d[:,0,:1]-v[:,0]*d[:,1,:1])*direction
    t=np.repeat(t,3,axis=0);b=np.repeat(b,3,axis=0)
    ok=(np.linalg.norm(src[:,:3],axis=1)>.001)&(np.abs(src[:,3])>.5)
    t[ok]=src[ok,:3]
    t-=n*np.sum(n*t,axis=1)[:,None]
    missing=np.linalg.norm(t,axis=1)<1.e-14
    t[missing]=np.cross(n[missing],np.eye(3)[np.argmin(abs(n[missing]),axis=1)])
    t=unit(t)
    sign=np.where(np.sum(np.cross(n,t)*b,axis=1)<0,-1,1)
    sign[ok]=np.sign(src[ok,3]).astype('i')
    return np.column_stack((t,sign)),int(np.count_nonzero(abs(det)<1.e-12)),int(ok.sum())
def cook(src,dst,report):
    with np.load(src,allow_pickle=False) as z:
        a=z['loops'];m=json.loads(str(z['meta']))
    if m['version']!=1 or m['unit_m']!=1 or m['axis']!='E,N,U':raise ValueError('WLX contract')
    if a.shape[1]!=17 or len(a)%3 or not len(a) or not np.isfinite(a).all():raise ValueError('Invalid loop data')
    p=native(a);n=native(a[:,3:6])
    if abs(p).max()>12000 or abs(a[:,6:8]).max()>1.e6:raise ValueError('Out of bounds')
    xyz=p.reshape(-1,3,3)
    area=np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0])
    mask=(np.linalg.norm(area,axis=1)>1.e-11)
    # Exact-position duplicates are audited, never globally welded. A hard
    # edge, opposite skin or separate layer may deliberately share positions.
    points=np.ascontiguousarray(p).view('V12').reshape(-1,3)
    signature=np.sort(points,axis=1).view('V36')
    duplicates=len(xyz)-len(np.unique(signature))
    degenerate=int((~mask).sum())
    if degenerate:
        a=a[np.repeat(mask,3)];p=native(a);n=native(a[:,3:6]);area=area[mask]
    if not len(a):raise ValueError('All triangles degenerate')
    if np.any(np.linalg.norm(n,axis=1)<.9):raise ValueError('Invalid normal on '+m['id'])
    n=unit(n)
    alignment=np.sum(unit(area)*n.reshape(-1,3,3).mean(1),axis=1)
    k=a[:,11];part=a[:,12]
    if not np.all((k>=0)&(k<=63)&(k==np.round(k))) or np.ptp(k.reshape(-1,3),axis=1).any():raise ValueError('Mixed or invalid kind')
    if np.ptp(part.reshape(-1,3),axis=1).max()>.00001:raise ValueError('part must be flat per triangle '+m['id'])
    # Repair only collapsed metric UVs on plain architectural surfaces.
    # Semantic UVs (leaf profiles, inscriptions, arch intrados) are untouchable.
    tex=a[:,6:8].reshape(-1,3,2);delta=tex[:,1:]-tex[:,:1]
    repair=(abs(delta[:,0,0]*delta[:,1,1]-delta[:,0,1]*delta[:,1,0])<1.e-12)&(k[::3]<=15)&(part[::3]==-1)
    for axis,pair in enumerate(((2,1),(0,2),(0,1))):
        rows=repair&(abs(area).argmax(1)==axis)
        tex[rows]=p.reshape(-1,3,3)[rows][:,:,list(pair)]
    a[np.repeat(repair,3),13:]=0
    tangent,flat_uv,from_mikk=tangent_basis(n,p,a[:,6:8],np.column_stack((native(a[:,13:16]),a[:,16])))
    v=np.zeros(len(p),dtype=format_v1)
    v['p']=p;v['n']=np.rint(n*32767);v['k']=k;v['part']=part
    v['uv']=a[:,6:8];v['t']=np.rint(tangent*127)
    pigment=a[:,8:11].copy()
    thaw=(k==26)&(part==337)
    if thaw.any():
        pigment[thaw]=.5+native(pigment[thaw]-.5)
    v['c'][:,:3]=np.rint(np.clip(pigment,0,1)*255);v['c'][:,3]=255
    # Keep primitive order and first occurrence vertex order. Deduplicate
    # only identical full vertices, including handedness and custom semantics.
    _,idx,inv=np.unique(v.view('V40'),return_index=True,return_inverse=True)
    order=np.argsort(idx); vertices=v[idx[order]]
    indices=np.argsort(order)[inv.ravel()].astype('<u4')
    payload=vertices.tobytes()+indices.tobytes()
    header=struct.pack('<4sIIII6f',b'WLM1',40,len(vertices),len(indices),zlib.crc32(payload),*p.min(0),*p.max(0))
    data=header+payload
    dest=dst/(m['id']+'.wlm');dest.parent.mkdir(exist_ok=True,parents=True)
    dest.with_suffix('.part').write_bytes(data)
    dest.with_suffix('.part').replace(dest)
    stats=dict(id=m['id'],unit='m',axis='E,U,S',source=m['source'],source_sha256=m['sha256'],
        vertex_count=len(vertices),triangles=len(indices)//3,bytes=len(data),min=p.min(0).tolist(),max=p.max(0).tolist(),
        degenerate_rejected=degenerate,coincident_triangles=duplicates,opposed_normals=int((alignment<-.01).sum()),
        uv_repaired=int(repair.sum()),uv_flat=flat_uv,mikk_loops=from_mikk,mirrored_objects=sum(o['mirrored'] for o in m['objects']),
        materials={s['name']:s for ob in m['objects'] for s in ob['materials']},sha256=hashlib.sha256(data).hexdigest())
    print(m['id'],stats['triangles'],'triangles, rejected',degenerate,'duplicate positions',duplicates,'flat UV',flat_uv,'opposed',stats['opposed_normals'])
    report=report/(m['id']+'.json');report.parent.mkdir(parents=True,exist_ok=True)
    report.write_text(json.dumps(stats,ensure_ascii=False,sort_keys=True,indent=2)+'\n')
    return stats
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('input',type=Path);ap.add_argument('dest',type=Path);ap.add_argument('audit',type=Path)
    args=ap.parse_args()
    paths=sorted(args.input.rglob('*.wlx')) if args.input.is_dir() else [args.input]
    if not paths:raise FileNotFoundError(args.input)
    seen=set()
    for path in paths:
        k=cook(path,args.dest,args.audit)['id']
        if k in seen:raise ValueError('Repeated asset: '+k)
        seen.add(k)
if __name__=='__main__':main()

"""Check Drape against the existing Salix mesh, the master, and its five receipts.
Use the paths in README.md from the project root. Requires Python 3 and NumPy.
"""
from pathlib import Path
import argparse,hashlib,json,struct,zlib
import numpy as np

VERTEX=np.dtype([('p','<f4',3),('n','<i2',3),('kind','B'),('reserved','B'),
                 ('st','<f4',2),('color','B',4),('part','<f4'),('tangent','i1',4)])
HEAD=struct.Struct('<4sIIII6f')
PHASE=.5085780621
FAIL=('opposed_normals','uv_flat','uv_repaired','degenerate_rejected',
      'coincident_triangles','mirrored_objects')
def need(ok,label):
    if not ok:raise ValueError(label)
def digest(data):
    return hashlib.sha256(data).hexdigest()
def triangles(data):
    magic,stride,count,n,check,*bounds=HEAD.unpack_from(data)
    need(magic==b'WLM1' and stride==VERTEX.itemsize and n%3==0,'WLM layout')
    need(len(data)==HEAD.size+stride*count+n*4 and zlib.crc32(data[HEAD.size:])==check,'WLM length/CRC')
    v=np.frombuffer(data,VERTEX,count,HEAD.size)
    need(np.isfinite(v['p']).all() and np.isfinite(v['st']).all(),'non-finite mesh')
    need(np.array_equal(v['p'].min(0),bounds[:3]) and np.array_equal(v['p'].max(0),bounds[3:]),'bounds')
    i=np.frombuffer(data,'<u4',n,HEAD.size+count*stride)
    tri=v[i.reshape(-1,3)]
    need(not np.any(np.ptp(tri['part'],axis=1)),'flat branch identifier')
    return tri,count

def check(master,base,assets,audit,wlx):
    source=digest(master.read_bytes())
    for lod in range(5):
        key='botany/qy-drape-'+str(lod)
        saved=json.loads((audit/(key+'.json')).read_text('utf-8'))
        data=(assets/(key+'.wlm')).read_bytes()
        need(saved['id']==key and saved['sha256']==digest(data),'asset identity')
        need(saved['source']==master.name and saved['source_sha256']==source,'master identity')
        need(all(saved[name]==0 for name in FAIL),'mesh audit')
        b,_=triangles((base/f'botany/salix-{lod}.wlm').read_bytes())
        a,n=triangles(data)
        need(n==saved['vertex_count'] and len(a)==saved['triangles'] and len(data)==saved['bytes'],'receipt')
        with np.load(wlx/(key+'.wlx'),allow_pickle=False) as file:
            meta=json.loads(str(file['meta']))
        need(meta['sha256']==source and meta['id']==key,'source report')
        index=0
        for ob in meta['objects']:
            if ob['name'].startswith('主干 · '):break
            index+=ob['triangles']
        else:raise ValueError('Missing trunk in '+key)
        trunk=ob['triangles']
        # One trunk per level. Compare all indexed attributes in draw order,
        # including the shape-key result, UV seams, normals and tangents.
        first=np.flatnonzero(b[:,0]['kind']==32)[0]
        need(b[first:first+trunk].tobytes()==a[index:index+trunk].tobytes(),'trunk changed')
        need(set(a[:,0]['kind'])==set(b[:,0]['kind']),'material family')
        counts=[]
        for k in (36,43):
            def parts(mesh):
                return np.unique(mesh[:,0]['part'][mesh[:,0]['kind']==k])
            p=parts(a)
            need(np.array_equal(p,parts(b)),'leaf phase L'+str(lod))
            counts.append([int(np.sum((p+.779*PHASE)%1.<.027)),int(p.size)])
        print('L%d'%lod,'trunk',trunk,'autumn/total',counts,'B6',len(b),'now',len(a),
              'vertices',n,'bytes',len(data))
    print('All five levels checked against',master.name,source)
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('master','base','assets','audit','wlx'):cli.add_argument(name,type=Path)
    check(**vars(cli.parse_args()))

"""Pack the eight Cycles tiles in shader layer order. Reject missing & flipped data."""
import argparse,hashlib,json,struct,zlib
from pathlib import Path
import numpy as np

def pack(root,out,audit):
    data=bytearray();record=[]
    for key in 'ashlar fir lacquer tile lime bronze slate bank'.split():
        info=json.loads((root/(key+'.json')).read_text())
        raw=(root/(key+'.rgba')).read_bytes()
        if hashlib.sha256(raw).hexdigest()!=info['sha256'] or info['size']!=512 or info['name']!=key:
            raise ValueError(key+' bake ID')
        tile=np.frombuffer(raw,np.uint8).reshape(512,512,4).astype(float)/255
        if np.max(((tile[:,:,:2]-.5)**2).sum(axis=2))>.25 or abs(tile[:,:,3].mean()-.5)>.12:
            raise ValueError(key+' channel range')
        stats=[]
        for axis in [0,1]:
            a=np.abs(tile-np.roll(tile,1,axis=axis)).mean(axis=(1-axis))
            ratio=(a[0]/np.maximum(a.mean(axis=0),1.e-6)).round(3)
            if np.max(ratio)>2.4:raise ValueError(key+' repeat edge '+str(ratio))
            stats.append(list(ratio))
        info.update(edge_ratio=stats,layer=len(record))
        record.append(info);data.extend(raw)
    out.parent.mkdir(parents=True,exist_ok=True)
    audit.parent.mkdir(parents=True,exist_ok=True)
    out.write_bytes(struct.pack('<4sIII',b'WLT1',512,len(record),zlib.crc32(data))+data)
    audit.write_text(json.dumps(record,indent=2)+'\n')
    print('Swatches',len(record),'tiles',len(data),'bytes',hashlib.sha256(data).hexdigest())
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('audit',type=Path)
    a=p.parse_args()
    pack(a.root,a.out,a.audit)

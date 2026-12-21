"""Read the seven bay plates plus a measured fibre residual, emit WLT1."""
import hashlib, json, struct, sys, zlib
from pathlib import Path
import bpy
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
import fibres

# UV metres per repeat and array layer are also specified by relief.glsl.
schema={'reference':(.60,.60),'cut':(2.32,.436),'end':(.412,.412),'film':(.36,.32),
        'clay':(.53,.38),'granite':(.4505,.4505),'chisel':(.68,.38)}

def pack(runtime,receipt):
    tiles=[]
    binary=b''
    images=[im for im in bpy.data.images if 'tile_key' in im]
    assert len(images)==len(schema)
    for idx,(name,pitch) in enumerate(schema.items()):
        im,=(im for im in images if im['tile_key']==name)
        assert im.packed_file and tuple(im.size)==(512,512)
        assert im.alpha_mode=='CHANNEL_PACKED' and im.colorspace_settings.name=='Non-Color'
        assert im['layer']==idx+17 and np.allclose(im['pitch_m'],pitch)
        data=np.empty(512*512*4,dtype=np.float32)
        im.pixels.foreach_get(data)
        data=data.reshape(512,512,4)
        assert np.isfinite(data).all() and data.min()>=0. and data.max()<=1.
        levels=np.rint(255*data).astype(np.uint8)
        assert np.max(np.linalg.norm(data[:,:,:2]*2.-1.,axis=2))<1.01
        slope=[]
        for axis in (0,1):
            diff=np.abs(np.roll(data.astype('d'),1,axis)-data)
            seam=diff.take(0,axis).mean(axis=0)
            slope.append(np.round(seam/np.maximum(diff.mean(axis=(0,1)),1.e-8),3).tolist())
        if name!='reference' and np.max(slope)>2.25:
            raise ValueError('Check opposite edges: '+name+str(slope))
        raw=levels.tobytes()
        tiles.append(dict(id=name,layer=idx+17,pitch_m=pitch,sha256=hashlib.sha256(raw).hexdigest(),
                          range_8bit=[levels.min((0,1)).tolist(),levels.max((0,1)).tolist()],
                          edge_over_interior=slope))
        binary+=raw
    scan=fibres.surface('walnut')
    raw=scan.tobytes()
    tiles.append(dict(id='fibre',layer=24,pitch_m=(1.,1.),sha256=hashlib.sha256(raw).hexdigest(),
                      range_8bit=[scan.min((0,1)).tolist(),scan.max((0,1)).tolist()]))
    binary+=raw
    result=struct.pack('<4sIII',b'WLT1',512,len(tiles),zlib.crc32(binary))+binary
    runtime.parent.mkdir(parents=True,exist_ok=True)
    receipt.parent.mkdir(parents=True,exist_ok=True)
    runtime.write_bytes(result)
    record=dict(id='bay',layout='linear RG normal, B roughness, A half reflectance',side=512,
                sha256=hashlib.sha256(result).hexdigest(),tiles=tiles)
    receipt.write_text(json.dumps(record,indent=2,sort_keys=True)+'\n',encoding='utf8')
    print(runtime.name,len(result),record['sha256'])

if __name__=='__main__':
    pack(*(Path(s) for s in sys.argv[sys.argv.index('--')+1:]))

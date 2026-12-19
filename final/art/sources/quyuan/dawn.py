"""Premultiplied shoot mipmaps. Run with Blender, no add-on or Pillow.

Write independent layers so a minified branch never samples its neighbour.
Fit the bilinear alpha test in each cell. Do not feed corrected mips back
into the next box filter. WLF2 places five 1024² maps after the leaf stack.
"""
from pathlib import Path
import hashlib, json, sys, zlib, struct
import bpy
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
import fibres

side=512
last=5
threshold=.479

def read(path,n):
    im=bpy.data.images.load(str(path.resolve()))
    im.alpha_mode='CHANNEL_PACKED'
    im.colorspace_settings.name='Non-Color'
    assert tuple(im.size)==(n,n)
    data=np.empty(n*n*4,np.float32)
    im.pixels.foreach_get(data)
    bpy.data.images.remove(im)
    return np.rint(data.reshape(n,n,4)*255).astype(np.uint8)

def interp(a):
    """Four sub-samples per mip texel, bilinear with a clamped border."""
    x=np.pad(a.astype('d'),1,mode='edge')
    return np.concatenate([((9*x[1:-1,1:-1]+3*x[1:-1,dx]+3*x[dy,1:-1]+x[dy,dx])*(1./16.)).ravel()
        for dx in (slice(0,-2),slice(2,None)) for dy in (slice(0,-2),slice(2,None))])

def correct(tile,want):
    alpha=tile[:,:,3:]
    raw=interp(alpha[:,:,0])
    k=int(len(raw)*(1.-want))
    mul=threshold/max(np.partition(raw,k)[k],.1)
    remap=np.clip(alpha*mul,0.,1.)
    out=tile*(remap/np.maximum(alpha,1.e-10))
    byte=np.rint(255*out).astype(np.uint8)
    return byte,dict(ordinary=round(float(np.mean(raw>=threshold)),6),
                     cut=round(float(np.mean(interp(byte[:,:,3]/255.)>=threshold)),6),
                     gain=round(float(mul),6))

def bank():
    """Unpack the measured ground from the same Blender file as its grid."""
    layers=[]
    for key in ('diff','nor_gl','rough','disp'):
        im=bpy.data.images['ore.'+key]
        assert tuple(im.size)==(1024,1024) and im.packed_file
        assert im.colorspace_settings.name==('sRGB' if key=='diff' else 'Non-Color')
        if key=='diff':
            assert im.is_float, 'The 16-bit soil pigment must be scene-linear on read'
        raw=np.empty(1024*1024*4,np.float32)
        im.pixels.foreach_get(raw)
        layers.append(raw.reshape(1024,1024,4))
    color,normal,rough,height=layers
    # Keep sRGB precision in the dark values; there is no hardware sRGB
    # conversion on this mixed data array. The lighting pass linearises once.
    rgb=np.where(color[:,:,:3]<.0031308,12.92*color[:,:,:3],
                 1.055*np.power(color[:,:,:3],1./2.4)-.055)
    maps=np.stack((np.concatenate((rgb,height[:,:,:1]),axis=2),
                   np.concatenate((normal[:,:,:3],rough[:,:,:1]),axis=2)))
    assert np.isfinite(maps).all() and .06<rgb.mean()<.59 and normal[:,:,2].mean()>.75
    return np.rint(maps.clip(0.,1.)*255).astype(np.uint8)

def prepare(src,runtime,audit):
    data=read(src/'feather.png',2048)
    bark=read(src/'cortex.png',1024)
    assert (data[:,:,:3]<=data[:,:,3:]).all() and bark[:,:,2].mean()>100
    assert (np.linalg.norm(bark[:,:,:2]*(2./255.)-1.,axis=2)<1.018).all()
    top=data.reshape(4,side,4,side,4).transpose(0,2,1,3,4).reshape(16,side,side,4)
    sizes=[]
    report=[]
    stream=bytearray(top.tobytes())
    for i,sheet in enumerate(top):
        a=sheet[:,:,3]
        assert max(a[:4].max(),a[-4:].max(),a[:,:4].max(),a[:,-4:].max())<126
        coverage=float(np.mean(interp(a/255.)>=threshold))
        assert .06<coverage<.65
        report.append(dict(id=i,coverage=round(coverage,6),mips=[]))
    work=top.astype('d')/255.
    for level in range(1,last+1):
        n=side>>level
        work=work.reshape(16,n,2,n,2,4).mean(axis=(2,4))
        for i,sheet in enumerate(work):
            out,row=correct(sheet,report[i]['coverage'])
            assert abs(row['cut']-report[i]['coverage'])<.018
            stream.extend(out.tobytes())
            report[i]['mips'].append(row)
        sizes.append([n,round(np.mean([r['mips'][-1]['ordinary'] for r in report]),5),
                        round(np.mean([r['mips'][-1]['cut'] for r in report]),5)])
    stream.extend(bark.tobytes())
    soil=bank()
    stream.extend(soil.tobytes())
    tissue=fibres.surface('cedar')
    stream.extend(tissue.tobytes())
    normals=read(src/'vanes.png',1024)
    assert (normals[:,:,:3]<=normals[:,:,3:]).all()
    assert np.max(np.abs(normals[:,:,3].astype('d')-data[:,:,3].reshape(1024,2,1024,2).mean(axis=(1,3))))<=1.01
    stream.extend(normals.tobytes())
    result=struct.pack('<4s6I',b'WLF2',side,16,last+1,1024,5,zlib.crc32(stream))+stream
    runtime.parent.mkdir(exist_ok=True,parents=True)
    audit.parent.mkdir(exist_ok=True,parents=True)
    runtime.write_bytes(result)
    receipt=dict(id='dawn',sha256=hashlib.sha256(result).hexdigest(),
                 bark_sha256=hashlib.sha256(bark.tobytes()).hexdigest(),
                 bed_sha256=hashlib.sha256(soil.tobytes()).hexdigest(),
                 tissue_sha256=hashlib.sha256(tissue.tobytes()).hexdigest(),
                 atlas_normal_sha256=hashlib.sha256(normals.tobytes()).hexdigest(),
                 leaf_sha256=hashlib.sha256(data.tobytes()).hexdigest(),
                 threshold=threshold,levels=last+1,side=side,layers=report,
                 layout='RGBA8 data, bottom-up. Premultiplied value/leaf/warmth/coverage. Bark XY/roughness/half reflectance. Ground sRGB/height. Ground GL normal/roughness. Fibre XY/roughness/half reflectance. Premultiplied spray normal XY/layer density/coverage.')
    audit.write_text(json.dumps(receipt,sort_keys=True,indent=2)+'\n',encoding='utf-8')
    print(runtime,len(result),receipt['sha256'],sizes)
if __name__=='__main__':
    prepare(*(Path(a) for a in sys.argv[sys.argv.index('--')+1:]))

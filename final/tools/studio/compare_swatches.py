"""Test RGBA data orientation against actual GL samples after the neutral display curve.

Run after palette.py, cook.py and retake.py (WL_INSPECT=5,11,14).
Evaluates field values inside all 8 fixture squares. Sampling coordinates
are in metres and derived from the same perspective projection.
"""
import csv,json,struct,zlib,argparse
from pathlib import Path
from PIL import Image
import numpy as np

def sample(layer,uv):
    """Linear reconstruction in the cyclic tile in the native bottom-up convention."""
    size=layer.shape[0];xy=uv*size-.5;ij=np.floor(xy).astype(int)
    x,y=ij.T;f=xy-ij;u,v=f[:,0:1],f[:,1:]
    r=lambda i,j:layer[(y+j)%size,(x+i)%size]
    return (r(0,0)*(1-u)+r(1,0)*u)*(1-v)+(r(0,1)*(1-u)+r(1,1)*u)*v
def display(rgb,pixel):
    x,y=pixel.T
    q=(x+.5)/1280-1;r=1-(y+.5)/640
    a=rgb*(1-.043*(q*q+r*r)-.036*q*q*r*r)[:,None]
    head=np.maximum(a-.5,0)
    linear=np.minimum(a,.5)+head/(1.+head*1.93)
    grey=linear@np.array([[.2126],[.7152],[.0722]])
    coat=grey*-.056+1.056*linear
    gamma=np.maximum(coat,.0001)**(1/2.2)
    k=np.clip((gamma+.13)/1.3,0,1)
    edge=k*k*(3-2*k)
    return (.74*gamma+.26*(np.array([.017,.023,.043])*(1-edge)+np.array([.997,.998,.999])*edge))*255
def measure(folder,atlas):
    meta=json.loads((folder/'transfer.json').read_text())
    assert meta['physical_width']==2.5 and meta['physical_height']==1.25
    raw=atlas.read_bytes()
    count=len(meta['tiles'])
    assert count in (7,8)
    assert struct.unpack_from('<4s3I',raw)==(b'WLT1',512,count,zlib.crc32(raw[16:]))
    tile=np.frombuffer(raw,np.uint8,offset=16).reshape(count,512,512,4).astype(float)/255
    read=lambda key:np.array(Image.open(folder/f'gl-{key}/board.png')).astype(float)
    normals=read(14);paint=read(11);albedo=read(5)
    assert normals.shape==paint.shape==albedo.shape==(1280,2560,3)
    for key in (14,11,5):
        station=next(csv.DictReader((folder/f'gl-{key}/stations.csv').read_text(encoding='utf-8-sig').splitlines()))
        assert abs(float(station['fov_y'])-23.536578)<.0001 and float(station['eye_y'])==64
    checks=[]
    for i,a in enumerate(meta['tiles']):
        p=np.array(a['pitch'])
        x,z=a['centre']
        xx,yy=np.mgrid[-224:225:4,-224:225:4].reshape(2,-1)
        pixels=np.column_stack((np.rint(1280+x*1024+xx),np.rint(640-z*1024+yy))).astype(int)
        col,row=pixels.T
        uv=(np.column_stack((col+.5-1280,640-row-.5))/1024-[x,z])/p+.5
        mip=np.clip(np.log2(.5/min(p)),0,1)
        coarse=tile[i].reshape(256,2,256,2,4).mean(axis=(1,3))
        def reference(pos):
            data=sample(tile[i],pos)*(1-mip)+sample(coarse,pos)*mip
            return np.column_stack((display(data[:,:3],pixels),display(np.repeat(data[:,3:],3,axis=1),pixels)[:,0]))
        expected=reference(uv)
        flipped=reference(uv*[1,-1])
        base=display((np.array(list(bytes.fromhex(a['srgb'])))/255)**2.2,pixels)
        error=np.abs(albedo[row,col]-base)
        got=np.column_stack((normals[row,col],paint[row,col,0]))
        results=dict(key=a['id'],points=len(got),pigment_p99=float(np.round(np.quantile(error,.99),3)))
        for j,k in enumerate(('x','y','roughness','paint')):
            diff=abs(got[:,j]-expected[:,j])
            results[k+'_mae']=round(float(diff.mean()),4)
            results[k+'_p99']=round(float(np.quantile(diff,.99)),4)
        results['flip_v_mae']=round(float(abs(flipped-got).mean()),4)
        results['correct_mae']=round(float(abs(expected-got).mean()),4)
        checks.append(results)
        print(a['id'],'p99',max(v for k,v in results.items() if k.endswith('_p99')),'mae',results['correct_mae'],'flipped',results['flip_v_mae'])
    with (folder/'transfer.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,list(checks[0]));w.writeheader();w.writerows(checks)
    for r in checks:
        assert r['correct_mae']<r['flip_v_mae'] and r['correct_mae']<1.2, r
        assert max(v for k,v in r.items() if k.endswith('_p99'))<4, r
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path);p.add_argument('atlas',type=Path)
    a=p.parse_args();measure(a.folder,a.atlas)

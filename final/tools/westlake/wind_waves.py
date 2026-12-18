"""Bake a periodic field of wind-wave slopes. NumPy, no network or scene images.

A directional, artist-shaped spectrum for the short wind chop of a lake.
The surface is not a simulation of West Lake or its measured wind record.
The vertex grid carries longer waves. Short wavelengths affect normals.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import numpy as np
N,L=192,160
BOX,PERIOD=9.6,7.25
MAGIC=b'WLW1'
def fields():
    k=2*np.pi*np.fft.fftfreq(N,d=BOX/N)
    x,z=np.meshgrid(k,k)
    r=np.hypot(x,z)
    m=np.maximum(1.e-9,r)
    rng=np.random.default_rng(0x19ef3057)
    # Spread of short waves widens toward high wavenumbers. Keep a small
    # counter-swell, suppress long modes already present on the vertex grid.
    spread=np.where(x>=0.,1.,.17)*(.106+np.abs(x/m)**2.6)
    weight=np.exp(-(8.75/m)**4-(m/45.)**5)*spread/m**3.71
    weight[(r<3.7)|(r>53.3)]=0
    field=(rng.standard_normal((N,N))+1j*rng.standard_normal((N,N)))*np.sqrt(weight)
    omega=np.sqrt(9.81*m+.000073*m**3)
    harmonics=np.rint(omega*PERIOD/(2*np.pi))
    active=(weight>0)
    details=dict(modes=int(active.sum()),side=N,frames=L,seed=0x19ef3057,
                 box_m=BOX,period_s=PERIOD,lambda_min_m=float(2*np.pi/r[active].max()),
                 lambda_max_m=float(2*np.pi/r[active].min()),
                 max_abs_angular_frequency_rounding_error=float(np.max(np.abs(
                    omega[active]-harmonics[active]*2*np.pi/PERIOD))),
                 shortest_period_samples=float(L/harmonics[active].max()))
    def make(j):
        # Real part imposes the negative-frequency partners. x,z are
        # angular wavenumbers, so -i*k gives the negative height gradient.
        h=field*np.exp(-2j*np.pi*(j%L)*harmonics/L)
        return np.fft.ifft2(-1j*np.array([x*h,z*h]),axes=(-2,-1)).real.transpose(1,2,0)
    slices=np.array([make(j) for j in range(L)])
    assert np.array_equal(slices[0],make(L))
    gain=28./slices[:,:,:,0].std()
    centered=np.rint(slices*gain)
    details['clipped_percent']=float((np.abs(centered)>127).mean()*100)
    values=np.clip(centered,-127,127)
    details['sigma_int']=values.std(axis=(0,1,2)).round(3).tolist()
    changes=np.sqrt((np.diff(values,axis=0)**2).mean(axis=(1,2,3)))
    wrap=np.sqrt(np.mean((values[0]-values[-1])**2))
    details['adjacent_rms_range']=[float(changes.min()),float(changes.max())]
    details['wrap_rms']=float(wrap)
    assert changes.min()*.97 <wrap<changes.max()*1.03
    assert details['clipped_percent']<.004
    return details,struct.pack('<4sIIff',MAGIC,N,L,BOX,PERIOD)+(values+128.).astype('u1').tobytes()
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('target',type=Path)
    p.add_argument('--verify',action='store_true')
    a=p.parse_args()
    d,data=fields()
    d.update(bytes=len(data),sha256=hashlib.sha256(data).hexdigest())
    if a.verify:
        if a.target.read_bytes()!=data:
            raise SystemExit('Mismatch in wave spectrum')
    else:
        a.target.write_bytes(data)
    print(json.dumps(d,indent=2))

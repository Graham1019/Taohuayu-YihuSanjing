"""Original metric reliefs for the east bay, plus a CC0 reference transfer.

Build once from source into a new directory. Keep edited data in the packed
.blend, which is the input to ordinary recooks. All arrays start at bottom left.
"""
from pathlib import Path
import hashlib
import json
import argparse
import numpy as np
from PIL import Image

root=Path(__file__).resolve().parent
N=512
tau=2*np.pi
v,u=(np.indices((N,N))+.5)/N
fu,fv=np.meshgrid(np.fft.fftfreq(N)*N,np.fft.fftfreq(N)*N)
tiles=[
    ('reference',.60,.60,'443021','细木 • 实测表面样片'),
    ('cut',2.32,.436,'905f44','顺木 • 纵切'),
    ('end',.412,.412,'82563d','端木 • 横断'),
    ('film',.36,.32,'7c3523','罩漆 • 刷痕'),
    ('clay',.53,.38,'5f6260','青瓦 • 窑面'),
    ('granite',.4505,.4505,'94928a','石作 • 晶斑'),
    ('chisel',.68,.38,'959084','石作 • 修面'),
]

def band(x,y=None):
    y=x if y is None else y
    a=rng.standard_normal(u.shape)
    a=np.fft.ifft2(np.fft.fft2(a)*np.exp(-.5*((fu/x)**2+(fv/y)**2))).real
    return (a-a.mean())/a.std()

def saturate(x):
    return np.clip(x,0.,1.)

def smooth(x):
    x=saturate(x)
    return x*x*(3-2*x)

def srgb(c):
    return np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4)

def slope_map(z,rough,light,sx,sy):
    # Differentials of relief in mm along the positive metric UV axes.
    def slope(i,repeat):
        return (np.roll(z,1,i)-np.roll(z,-1,i))*(N*.0005/repeat)
    dx,dy=slope(1,sx),slope(0,sy)
    w=.5/np.sqrt(dx**2+dy**2+1.)
    return np.stack((.5+dx*w,.5+dy*w,rough,light*.5),axis=-1)

def reference():
    """1k original → 512. Rotate the coordinates AND tangent components."""
    hashes={'col':'61dfb743d7f6364ac328f697f8e5707f66cb4c1f576e93d516db6ba47db5ec47',
            'nor_gl':'ed173765ea09b3f19ddb2ab71e8d205815b980263c3dcb71695c13f704663514',
            'rough':'0e8cd8d6f16e7a05278ed45f11b51fb6e5d227e71c71d5a556f1a939d513694d'}
    def channel(k):
        p=root/'wood'/f'fine_grained_wood_{k}_1k.png'
        if hashlib.sha256(p.read_bytes()).hexdigest()!=hashes[k]:
            raise ValueError('See wood/README.md for the original '+k)
        raw=(np.array(Image.open(p).convert('RGB'))[::-1]/255.).transpose(1,0,2)[::-1]
        if k=='col':raw=srgb(raw)
        return raw.reshape(N,2,N,2,3).mean(axis=(1,3))
    rgb=channel('col')
    energy=rgb@np.array([.2126,.7152,.0722])
    level=np.clip(energy/energy.mean(),.38,1.91)
    normal=channel('nor_gl')*2-1
    normal/=np.maximum(1e-6,np.linalg.norm(normal,axis=2,keepdims=True))
    return np.stack((.5+.5*normal[:,:,1],.5-.5*normal[:,:,0],
                     channel('rough')[:,:,0],level*.5),axis=-1)

def wood():
    # Squared stock. Tangential wandering, compressed late wood and rays
    # follow the grain. Alternate wide and narrow growth bands.
    base=band(1.2,3.8)
    flow=band(1.3,13)
    short=band(6,95)
    fibre=band(12,194)
    vessel=smooth((band(22,187)+.28*short-1.45)*1.5)
    w=v+.0046*base+.0017*flow+.00043*short
    ring=40*w+.37*np.sin(tau*4*w)+.36*np.sin(tau*1*w+.58)+.11*np.cos(tau*11*v)
    late=smooth((np.cos(tau*ring)-.42)*1.64)
    late*=.51+.49*smooth(.41+.29*flow)
    fleck=smooth((band(27,63)+.34*fibre-1.68)*1.94)
    stripe=band(1.33,32)+.3*band(2.7,157)
    z=.019*fibre+.043*short-.041*vessel-.081*late+.025*flow-.049*fleck
    val=1.036+.045*base+.046*stripe+.058*short+.027*fibre-.155*vessel-.195*late+.096*fleck
    r=.413+.027*stripe+.051*late+.086*vessel+.029*base+.011*fibre
    return z,r,val

def endgrain():
    # Book-matched cross sections. The centre is off-axis. The square is
    # periodic in both directions, with thin radial checks confined to pores.
    x,y=np.sin(np.pi*(u-.29))/np.pi,np.sin(np.pi*(v-.65))/np.pi
    dist=np.sqrt(x*x+y*y+.000004)
    age=dist*42+.147*band(2.8)+.027*band(25)
    rays=np.cos(36*np.arctan2(y,x)+.21*band(5))**10
    rays*=1.-smooth((dist-.158)/.118)
    pore=smooth((band(136)+.33*band(31)-1.18)*1.44)
    late=smooth((np.cos(tau*age)+.011)*2.08)
    z=.038*band(88)-.058*late-.047*pore+.046*rays
    return z,.472+.074*pore+.043*band(48),1.057-.163*late-.13*pore+.067*band(6)+.158*rays

def lacquer():
    # Opaque coating. Fine directional flow in the film over a level ground.
    drag=band(4.7,111)
    leveling=band(22)
    orange=band(161)
    nicks=smooth((band(14.7,191)+.245*leveling-2.27)*1.42)
    z=.0042*orange+.0042*drag+.014*leveling-.013*nicks
    r=.309+.039*leveling+.022*orange+.017*drag+.026*band(3)+.074*nicks
    return z,r,1.+.015*drag+.021*leveling+.019*band(2)-.032*nicks

def fired():
    # Fired surface, longitudinal flow down the roof and small trapped pits.
    fine=band(157)
    burn=band(3,7)
    hot=band(16,49)
    pits=smooth((.333*hot+fine-1.417)*1.8)
    flow=band(3,93)
    slip=smooth(.32+.27*burn+.17*hot)
    z=.14*burn+.016*hot+.018*fine+.019*flow-.071*pits
    r=.568+.058*hot+.047*flow-.103*slip+.179*pits
    return z,r,1.+.058*burn+.034*hot+.035*flow-.174*pits+.039*slip


def dressed():
    # Dressing punches in imperfect combs. Contact wear is applied later,
    # in position relative to the nose of the individual, installed stair.
    marks=np.zeros_like(u)
    for row in range(70):
        y0=row/70.
        ang=rng.uniform(-.29,-.146)
        for x0 in np.arange(rng.uniform(0,.02),1.,.014):
            if rng.random()<.315:continue
            rx,ry=rng.uniform(.004,.009),rng.uniform(.0017,.0047)
            px,py=int(x0*N),int((y0+rng.uniform(-.0023,.0023))*N)
            i,j=np.mgrid[py-6:py+7,px-7:px+8]
            du,dv=(j-px)/N,(i-py)/N-ang*(j-px)/N
            t=(du/rx)**2+(dv/ry)**2
            marks[i%N,j%N]+=smooth(1.-t)*rng.uniform(.32,1.)
    grain=band(153)
    chisel=marks*smooth(.535+.255*band(3))
    return (.037*grain-.391*chisel+.071*band(29),
            .683+.155*chisel+.042*grain+.033*band(28),
            1.+.058*grain-.213*chisel+.037*band(5))

def build(dst,stone):
    global rng
    dst.mkdir(parents=True, exist_ok=False)
    records=[]
    for i,(key,x,y,color,label) in enumerate(tiles):
        rng=np.random.default_rng(94071+i)
        if i==0:
            pixels=reference()
        elif key=='granite':
            pixels=np.fromfile(stone,dtype=np.uint8).reshape(N,N,4)/255.
        else:
            fields={'cut':wood,'end':endgrain,'film':lacquer,'clay':fired,'chisel':dressed}[key]()
            pixels=slope_map(*fields,x,y)
        pixels=np.rint(255*saturate(pixels)).astype(np.uint8)
        raw=pixels.tobytes()
        (dst/(key+'.rgba')).write_bytes(raw)
        records.append(dict(key=key,label=label,index=i+17,repeat=[x,y],color=color,
            sha256=hashlib.sha256(raw).hexdigest(),
            mean=np.round(pixels.mean(axis=(0,1)),3).tolist(),
            std=np.round(pixels.std(axis=(0,1)),3).tolist()))
    (dst/'tiles.json').write_text(json.dumps(records,indent=2,ensure_ascii=False)+'\n',encoding='utf8')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('dst',type=Path)
    p.add_argument('stone',type=Path,help='granite.rgba from the mineral offcut')
    build(**vars(p.parse_args()))

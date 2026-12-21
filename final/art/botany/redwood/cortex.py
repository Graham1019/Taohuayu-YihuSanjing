"""Original longitudinal bark relief in a 1.75 m by 0.96 m repeating domain.

The red and green samples encode signed tangent XY with green along increasing
V. Blue is roughness. Alpha is half the brightness multiplier, not opacity.
"""
from pathlib import Path
import argparse
import numpy as np
from PIL import Image

SIZE=1024
U,V=np.meshgrid(*[(np.arange(SIZE,dtype=np.float32)+.5)/SIZE]*2)

def smooth(x):
    t=np.clip(x,0.,1.)
    return t*t*(3.-2.*t)

def table(rng,u,v,nx,ny):
    """Periodic bicubic blending of separate rows of strip parameters."""
    surface=rng.random((ny,nx),dtype=np.float32)*2.-1.
    x=u*nx;y=v*ny
    i=np.floor(x).astype(np.int32);j=np.floor(y).astype(np.int32)
    a=smooth(x-i.astype(np.float32));b=smooth(y-j.astype(np.float32))
    lo=surface[j%ny,i%nx]*(1.-a)+surface[j%ny,(i+1)%nx]*a
    hi=surface[(j+1)%ny,i%nx]*(1.-a)+surface[(j+1)%ny,(i+1)%nx]*a
    return lo+(hi-lo)*b

def plates(rng,u,v,count,turns):
    """A frayed, recessed boundary with a lip along the old bark strip."""
    cells=v*count
    ridge=np.floor(cells+.5)
    stripe=ridge/count
    wander=table(rng,u,stripe,turns,count)
    width=table(rng,u,stripe,turns+3,count)
    split=table(rng,u,stripe,turns*2,count)
    drift=cells-ridge-.273*wander
    side=np.abs(drift)/(.059+.029*width)
    strength=.37+.63*smooth(.56+split)
    furrow=np.exp(-.74*side**1.25)*strength
    lip=np.exp(-.5*((drift-.127)/.072)**2)*strength
    slope=np.exp(-.37*(side*.421)**1.6)*strength
    return furrow,lip,slope

def splinters(rng,u,v,nx,ny):
    """Irregular break lines on a layer of raised, elongate bark plates."""
    x=u*nx;y=v*ny
    ix=np.floor(x).astype(np.int32);iy=np.floor(y).astype(np.int32)
    shape=(ny,nx)
    def rnd():return rng.random(shape,dtype=np.float32)
    center_x=.038+.941*rnd()
    center_y=.06+.881*rnd()
    shade=.28+.711*rnd()
    shear=(rnd()-.5)*.541
    closest=np.full_like(x,20.)
    next_best=np.full_like(x,20.)
    colour=np.zeros_like(x)
    for i in (-1,0,1):
        for j in (-1,0,1):
            a=(ix+i)%nx;b=(iy+j)%ny
            du=x-(ix+i).astype(np.float32)-center_x[b,a]
            dv=y-(iy+j).astype(np.float32)-center_y[b,a]+shear[b,a]*du
            d=(du*du+dv*dv)*(1.17-.291*shade[b,a])
            nearer=d<closest
            next_best=np.minimum(next_best,np.where(nearer,closest,d))
            closest=np.minimum(closest,d)
            colour=np.where(nearer,shade[b,a],colour)
    edge=np.sqrt(next_best)-np.sqrt(closest)
    crease=np.exp(-edge*22.)
    rim=np.exp(-((edge-.112)/.073)**2)
    return crease,rim,colour-.621

def make():
    rng=np.random.default_rng(5660122)
    def g(x,y):return table(rng,U,V,x,y)
    knot=g(4,5)
    chisel=g(47,153)
    cambium=g(89,83)
    rind=g(252,426)
    fibre=g(106,604)
    dust=rng.uniform(-1,1,(SIZE,SIZE)).astype(np.float32)
    u=U+.017*g(5,13)+.006*g(16,27)+.002*cambium
    v=V+.021*knot+.009*g(10,9)+.0043*g(24,28)+.0023*g(41,48)+.00053*rind
    f1,l1,s1=plates(rng,u,v,17,4)
    f2,l2,s2=plates(rng,U,v+.00071*cambium,51,8)
    f3,l3,s3=plates(rng,U,v+.00056*fibre+.0004*dust,118,19)
    # Axial fibres lie on raised strips. Short transverse cuts terminate
    # some of them independently without a regular horizontal time scale.
    fibres=table(rng,u,v,64,381)
    strips=table(rng,u,v,6,42)
    patina=table(rng,u,v,23,47)
    cross=smooth((g(112,49)-.64)*4.)*smooth(g(21,93)+.205)
    # Larger plates separate at different heights. The smaller pale
    # ridges, inner slits and rough-edged bark chips cross the long bands.
    uf=U+.024*g(3,11)+.013*g(18,32)+.004*g(47,38)+.002*g(92,64)
    vf=v+.006*g(19,30)+.00178*g(73,117)+.00073*rind
    fissure,lip,flake=splinters(rng,uf,vf,6,13)
    split,curl,chip=splinters(rng,uf+.001*fibre,vf,21,43)
    patch=smooth(.41+patina*.65+.49*cambium)
    stain=g(21,16)+.537*patina+.372*g(63,39)
    f1*=.184+.717*patch
    s1*=.165+.631*patch
    adhesion=smooth(.537+.723*g(7,17)+.19*chisel)
    f2*=.113+.814*adhesion
    l2*=.164+.774*adhesion
    s2*=.217+.693*adhesion
    height=(1.179*strips+1.62*patina-5.93*f1+.871*l1-3.16*s1
            -3.16*f2+.84*l2-1.56*s2-1.1*f3+.41*l3-.64*s3
            +.481*chisel+.14*rind+.319*fibres+.273*fibre+.084*dust-.856*cross)*.001
    height+=.001*(-5.25*fissure+1.411*lip+3.19*flake-1.33*split+
                   .382*curl+1.644*chip+.417*stain+.32*cambium)
    rough=.831-.063*strips+.061*f1+.049*f2+.036*chisel+.016*rind+.017*dust
    pigment=(1.+.095*strips+.055*patina-.309*f1+.141*l1-.094*s1
             -.218*f2+.127*l2-.087*s2-.093*f3+.094*l3-.051*s3
             +.044*knot+.036*chisel+.037*cambium+.043*rind+.094*fibres+.036*fibre
             +.048*dust-.12*cross)
    pigment+=(-.424*fissure+.133*lip+.273*flake-.151*split+
              .065*curl+.257*chip+.11*stain-.073*cross)
    pigment=np.maximum(.283,pigment)
    pigment/=pigment.mean()
    dx=(np.roll(height,1,1)-np.roll(height,-1,1))*(SIZE/3.5)
    dy=(np.roll(height,1,0)-np.roll(height,-1,0))*(SIZE/1.92)
    normal=1./np.sqrt(1.+dx*dx+dy*dy)
    linear=np.stack(((dx*normal+1.)*.5,(dy*normal+1.)*.5,rough,pigment*.5),axis=-1)
    return np.rint(np.clip(linear,0,1)*255).astype(np.uint8)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('file',type=Path)
    out=p.parse_args().file.resolve()
    if out.exists():raise FileExistsError(out)
    out.parent.mkdir(parents=True,exist_ok=True)
    data=make()
    print('cortex, RGBA mean',data.mean((0,1)), 'std',data.std((0,1)))
    Image.fromarray(data[::-1]).save(out)

if __name__=='__main__':main()

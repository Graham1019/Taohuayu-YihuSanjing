"""Bake a single closed indexed stone from the brush outlines, in metres.

Python 3.12, numpy 2.3.5, scipy 1.16.3 and Pillow 13.0.0. Offline only.
"""
import struct
from pathlib import Path
import numpy as np
from scipy.ndimage import distance_transform_edt as edt, gaussian_filter, map_coordinates
from scipy.spatial import Delaunay, ConvexHull, cKDTree
from lettering import TAO, HUA, YUAN, ink

ROOT = Path(__file__).resolve().parents[2]
FILE = ROOT / 'assets' / 'stone' / 'spring.stone'
SEED = 423107
N = 1536
DMAX = .028
# Centre x, centre y, width of the square (metres), small rotation (degrees).
LAYOUT = [(-.047, 2.32, .615, 1.0), (-.040, 1.60, .609, -.8), (-.047, .88, .623, -.35)]
ANGLE = 90
SLOPE = 1/np.tan(np.deg2rad(.5*ANGLE))

# The front rim is a convex construction polygon. The final silhouette is
# formed AFTER tessellation by nonuniform extrusion and coherent deformation.
P = np.array([(-.61,-.12),(.63,-.12),(.66,.10),(.61,1.75),(.57,2.24),
              (.52,2.56),(.42,2.73),(.19,2.92),(.02,2.946),(-.15,2.94),
              (-.31,2.88),(-.51,2.71),(-.58,2.33),(-.606,1.92),(-.63,.6),(-.625,.08)])
HULL = ConvexHull(P)
RIM = np.vstack([np.linspace(a,b,int(np.ceil(np.linalg.norm(b-a)/.024)),endpoint=False)
                 for a,b in zip(P,np.roll(P,-1,axis=0))])

def gap(xy):
    """Distance inside the nearest construction half-space."""
    return -(xy @ HULL.equations[:,:2].T + HULL.equations[:,2]).max(axis=1)

def thin(pixel_xy, radius, rng):
    """Greedy Poisson disk subset. Stable seeded order avoids scanline bias."""
    xy=pixel_xy[rng.permutation(len(pixel_xy))]
    space=xy/radius
    cell={}
    selected=[]
    for i,(x,y) in enumerate(space.tolist()):
        k,l=int(x),int(y)
        good=True
        for dx in (-1,0,1):
            for dy in (-1,0,1):
                for a,b in cell.get((k+dx,l+dy),()):
                    if (a-x)**2+(b-y)**2<1:
                        good=False
                        break
                if not good: break
            if not good: break
        if good:
            cell.setdefault((k,l),[]).append((x,y))
            selected.append(i)
    return xy[selected]

def contour(s, level):
    """Linear crossing of every edge straddling a signed level."""
    positive=s>level
    i,j=np.nonzero(positive[:,1:]!=positive[:,:-1])
    x=j+(level-s[i,j])/(s[i,j+1]-s[i,j])
    k,l=np.nonzero(positive[1:,:]!=positive[:-1,:])
    y=k+(level-s[k,l])/(s[k+1,l]-s[k,l])
    return np.column_stack([np.r_[x,l],np.r_[i,y]])

def carve(strokes, layout, rng):
    cx,cy,w,tilt=layout
    step=w/N
    mask=ink(strokes,N)
    # In/out Euclidean distances in metres, half-texel correction and a
    # sub-millimetre rounding pass to remove raster stairsteps.
    s=gaussian_filter((edt(mask)-edt(~mask)-(mask.astype(float)-.5))*step,.00071/step)
    # Dense samples at each rim and floor break. Wider faces use larger cells.
    bands=[]
    for h,radius in [(0,.00265),(.00235,.0035),(-.0027,.0044),(.008,.0045),
                     (.016,.0055),(.0235,.004),(.028,.003)]:
        bands.append(thin(contour(s,h),radius/step,rng))
    # Local loss of signed-distance slope locates the tapered floors of
    # narrow strokes and junctions. Include ridgeline samples explicitly.
    d2=4*s-sum(np.roll(s,side,axis=ax) for side in (-4,4) for ax in (0,1))
    i,j=np.nonzero((d2>.0012)&(s>.00012)&(s<DMAX+.001))
    bands.append(thin(np.c_[j,i],.0019/step,rng))
    # Guard samples outside the letters, including the uncut counters.
    bands.append(thin(contour(s,-.0105),.009/step,rng))
    a=np.vstack(bands)
    close=cKDTree(a).query_pairs(.00085/step,output_type='ndarray')
    keep=np.ones(len(a),bool)
    keep[close[:,1]]=False
    a=a[keep]
    d=np.clip(map_coordinates(s,a[:,::-1].T,order=1)*SLOPE,0,DMAX)
    d[d<1e-7]=0
    t=np.deg2rad(tilt)
    rot=np.array([[np.cos(t),np.sin(t)],[-np.sin(t),np.cos(t)]])
    points=(a-N/2)*[step,-step] @ rot + [cx,cy]
    print('glyph', len(points), 'points, edge gap', gap(points).min(), 'maximum depth', d.max())
    assert gap(points).min()>.133
    return points,d,s

def smooth(edge0,edge1,t):
    a=np.clip((t-edge0)/(edge1-edge0),0,1)
    return a*a*(3-2*a)

def skin(xy, z, r):
    """Asymmetric bulk and weathering. The dressing fades into the hewn face.
    r is the fraction of the way through the external bevel at this Z.
    The back and the face use the same map at their own rim as the side wall.
    """
    x,y=xy.T
    s=np.sin
    d=gap(xy)
    edge=1-smooth(0,.121,d)
    edge2=1-smooth(0,.174,d)
    # Scale in x and y about the centre of mass, with a twist at the back.
    u=(x+.025)/.617
    v=(y-1.39)/1.56
    a=.398-z
    body=r*(.119+.018*s(y*7.8+4*x)+.016*s(5*x-10*z+1.4*y))
    # Layered striations and erosion following the stone, locally continuous.
    broad=.020*s(5.1*y+6.8*x+z*9)+.012*s(11.3*y-5*x+z*8)+.010*s(20*y+x*12+z*11)
    chip=.006*s(30*y-23*x+z*24)+.003*s(38*y+47*x-z*44)+.002*s(85*y+30*x)
    sx=x + u*body + edge2*(broad+chip) + .019*a*s(y*2.1-1.6)-.023*a
    sy=y + .90*v*body + edge*(.009*s(17*x+7*y+9*z)+.006*s(29*x-13*z+3*y)+.50*chip)
    rough=.0017*s(8*y+5*x)+.0012*s(14*x-6*y)+.0005*s(39*x+18*y)
    # Bevel the cut face into the raw material; the back has greater relief.
    sz=z + rough*(1+4*a) + edge2*(.44*broad+.75*chip) - edge2*(.036-.034*a)
    # Broad fractures interrupt the upright outline. Keep the dressing field
    # fixed and shear only the shoulders, crown and foot of the stone.
    left=smooth(.358,.726,-sx)
    right=smooth(.31,.748,sx)
    high=smooth(2.65,3.04,sy)
    foot=1-smooth(.0,.53,sy)
    sx+=left*(.037*np.exp(-((sy-1.67)/.38)**2)-.023*np.exp(-((sy-2.35)/.21)**2)
              +.012*s(10*sy+2*sz)-.012*foot+.020*smooth(1.86,2.01,sy))
    sx+=right*(-.116*smooth(1.4,2.35,sy)+.019*foot-.023*np.exp(-((sy-.79)/.22)**2)
               +.017*s(6*sy+4*sz)-.033*smooth(.84,1.01,sy))
    # Two broad planar spalls concentrate the asymmetry near the shoulder
    # and foot, with worn ridges at the transition.
    sx+=left*.060*smooth(2.37,2.71,sy-.12*sz)
    sx-=right*.048*smooth(.02,.28,sy+.25*sz)*(1-smooth(.34,.86,sy))
    sx-=.028*high
    sy+=high*(-.108*sx-.029+.016*s(12*sx+5*sz))
    sz+=edge2*(left*(.027*s(3.7*sy-1.1)+.011*s(17*sy-14*sz))
               +right*(.022*s(6.8*sy+2.3)+.016*s(23*sy+2*sz)))
    return np.column_stack([sx,sy,sz])

def build():
    rng=np.random.default_rng(SEED)
    letters=[carve(strokes,layout,rng) for strokes,layout in zip((TAO,HUA,YUAN),LAYOUT)]
    def scatter(n):
        xy=rng.uniform([-.64,-.13],[.67,2.96],size=(n,2))
        return xy[gap(xy)>.012]
    def cap(front):
        # Poisson-disk samples are denser near the transition to the bevel.
        xy=scatter(55000)
        near=gap(xy)<.20
        body=np.vstack([thin(xy[near]+1,.019,rng)-1,thin(xy[~near]+1,.030 if front else .036,rng)-1])
        if front:
            pts=np.vstack([a for a,d,s in letters])
            ds=np.concatenate([d for a,d,s in letters])
            body=body[cKDTree(pts).query(body)[0]>.002]
            # An occasional coarse sample can lie on a wide stroke. Evaluate
            # the same SDF there; never introduce a surface-height spike.
            dep=np.zeros(len(body))
            for (cx,cy,w,deg),(_,_,s) in zip(LAYOUT,letters):
                t=np.deg2rad(deg)
                rot=np.array([[np.cos(t),np.sin(t)],[-np.sin(t),np.cos(t)]])
                ix=((body-[cx,cy]) @ rot.T)/[w,-w]*N+N/2
                dep=np.maximum(dep,np.clip(map_coordinates(s,ix[:,::-1].T,order=1)*SLOPE,0,DMAX))
            xy=np.vstack([RIM,body,pts])
            depth=np.r_[np.zeros(len(RIM)),dep,ds]
        else:
            xy=np.vstack([RIM,body])
            depth=np.zeros(len(xy))
        triangulation=Delaunay(xy)
        assert not len(triangulation.coplanar)
        indices=triangulation.simplices
        # Qhull may add zero-area fans on a nominally straight rim.
        # Discard only those and check that every intended edge remains.
        areas=np.linalg.det(xy[indices[:,1:]]-xy[indices[:,:1]])
        assert np.all(indices[np.abs(areas)<1e-13]<len(RIM))
        indices=indices[areas>1e-13]
        edges=np.sort(np.vstack([indices[:,[i,(i+1)%3]] for i in range(3)]),axis=1)
        unique,counts=np.unique(edges,axis=0,return_counts=True)
        assert counts.max()==2
        boundary=unique[counts==1]
        ring=np.arange(len(RIM))
        expected=np.sort(np.c_[ring,np.roll(ring,-1)],axis=1)
        assert set(map(tuple,boundary))==set(map(tuple,expected))
        if not front: indices=indices[:,::-1]
        vertices=skin(xy,.398 if front else -.42,0.0)
        vertices[:,2]-=depth
        return np.c_[vertices,depth], indices

    face,ti=cap(True)
    back,bi=cap(False)
    print('cap sizes',len(face),len(back),'rim',len(RIM))
    # Counter-clockwise boundary viewed from +Z, with common rim vertices.
    vs=[face,back]
    fs=[ti,bi+len(face)]
    ring=np.arange(len(RIM))
    offset=len(face)+len(back)
    prev=ring
    profile=[(.398,0),(.359,.44),(.305,.74),(.213,.91),(.074,1.0),
             (-.12,.96),(-.27,.84),(-.35,.60),(-.42,0)]
    layers=np.vstack([np.linspace(a,b,int(np.ceil(np.linalg.norm((np.array(b)-a)*[1,.11])/.033)),
                      endpoint=False) for a,b in zip(profile,profile[1:])])
    for z,r in list(layers[1:])+[profile[-1]]:
        if r==0:
            nxt=ring+len(face)
        else:
            vs.append(np.c_[skin(RIM,z,r),np.zeros(len(RIM))])
            nxt=ring+offset
            offset+=len(RIM)
        fs.extend([np.c_[prev,nxt,np.roll(prev,-1)],np.c_[np.roll(prev,-1),nxt,np.roll(nxt,-1)]])
        prev=nxt
    return np.vstack(vs).astype('<f4'), np.vstack(fs).astype('<u4')

def save(v,f):
    print('vertices',len(v),'triangles',len(f),'bounds',v.min(axis=0),v.max(axis=0))
    data=v.tobytes()+f.tobytes()
    h=2166136261
    for b in data:
        h=((h^b)*16777619)&0xffffffff
    FILE.parent.mkdir(exist_ok=True)
    FILE.write_bytes(struct.pack('<8sIII',b'GROVEST1',len(v),f.size,h)+data)
    print('mesh',FILE,'payload FNV-1a',hex(h))

if __name__=='__main__':
    save(*build())

"""Fitted beds at the far spire and the three dawn redwoods behind Yingxun.

Work in east, north and metres above lake datum. One visible bed at a
time. The signed road, tree and cliff survey is independent of texture
coordinates or camera projection. The garden details are inferred.
"""
from pathlib import Path
import argparse
import struct
import zlib
import sys

from functools import partial
from math import cos, sin, radians

import numpy as np
from mathutils import Vector as V, Matrix
from mathutils.bvhtree import BVHTree
from mathutils.geometry import barycentric_transform

here=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(here))
from verge import Border,build
from landing import Site,ease,reed,distribution,field
from atelier import Sheet

DATUM=('Local east and north. Pivots E,S (m)  arch (-1696.761,-903.77), '
       'ridge (-1733.186,-908.257), hollow (-1728.5,-907.5), brink (-1726.23,-909).')

WEST=(
    Border('arch','隔岸偏锋',41837,.373,-.29,-.05,.99875,.166,.06,()),
    Border('ridge','高梢临水',35897,-.243,.393,-.991,.137,.057,.19,()),
    Border('hollow','夹道隙间',49761,.211,.164,.989,-.146,.081,.13,
           ((-.294,.041,.054),(-.161,.034,.061),(.067,.064,.069),(.298,.055,.043))),
    Border('brink','圆肩林内',88617,.07,-.146,.993,-.124,.102,.062,()),
)

# Three 453 mm courses. The leading edge coincides with the joint in
# each of the outer 843 mm paving units. Cut the middle one to half.
WEST_EDGE,SOUTH,NORTH=-.9145,-.594,.765
STRIP=.072

class Plot(Site):
    def profile(self,record):
        mm=super().profile(record)
        if self.verge.name!='hollow':return mm
        row,col=np.indices(mm.shape[:2])
        x,y=(col-180)*.01,(180-row)*.01
        self.opening=np.minimum(x-WEST_EDGE,np.minimum(NORTH-y,y-SOUTH))
        self.old=mm[:,:,4].copy()*.001
        # The run remains continuous under the inset soil. Record the
        # cut of the pavers on the planting surface only. Keep stones
        # and the path outside this opening as hard limits.
        mm[:,:,4]=np.maximum(mm[:,:,4],np.rint(self.opening*1000.))
        return mm

    def map_surface(self):
        if self.verge.name!='ridge':return
        # The continuous gradient on the west face reaches 1.35. Follow
        # the arc length of each cross section from the dry centre out.
        # The north coordinate is fixed. This map has positive Jacobian
        # even when a low course of stones overhangs the section.
        z=self.soil
        length=np.hypot(np.diff(z,axis=1),.01)
        along=np.pad(np.cumsum(length,axis=1),((0,0),(1,0)))
        self.u+=(along-along[:,180:181]-self.e)/2.35

    def waterline(self):
        # At the base of the ledge, downward rays hit the stone top.
        # The visible side of the slope continues below it. Tuck the
        # bank into that void; do not put seeds on the projecting rock.
        x=self.e
        y=self.n
        # Feather the exposed uphill side into the cut turf. Its opening
        # is wider near the sedges than at the lip of the buttress.
        limit=-.336+.491*ease(.682,1.22,y)
        north=np.minimum.reduce((x+.893,limit-x,y-.399,1.616-y))
        south=np.minimum.reduce((x+.902,-.349-x,y+.689,.516-y))
        apron=np.minimum(np.maximum(north,south),self.soil-.014)
        band=ease(-.025,.084,apron)
        ramp=np.clip(.014+.0037*self.grit,.006,.022)
        self.reach=np.maximum(self.reach,apron)
        self.height=np.maximum(self.height,self.soil-.017+band*(ramp+.017))
        transition=np.minimum(limit-x,1.626-y)
        cover=ease(.015,.415,transition+.065*self.grit)
        self.weight=np.maximum(self.weight,band*.911*cover)
        self.moist=np.maximum(self.moist,band*.969)

    def __init__(self,*args,**kwargs):
        super().__init__(*args,**kwargs)
        if self.verge.name=='ridge':self.waterline()
        if self.verge.name!='hollow':return
        width=ease(.13,.022,self.old)
        within=self.opening-.027
        extra=np.minimum(within,.16+self.edge)
        cut=width*ease(-.014,.035,extra)
        self.reach=np.where(self.old<.119,np.maximum(extra,self.reach),self.reach)
        self.height=np.maximum(self.height,self.soil-.016+cut*(.032+.0037*self.grit))
        self.weight=np.maximum(self.weight,.91*cut)
        self.clearance=np.minimum(self.clearance,np.maximum(0.,self.opening-STRIP)+np.maximum(0.,self.old))
        # Keep the soil profile under the kerb on all three reductions.
        # It may touch the rough bedding course, never the finished face.
        overlap=(self.old<.114)&(self.opening<STRIP+.013)
        self.height=np.where(overlap,np.minimum(self.soil+.009,self.height),self.height)
        self.height=np.minimum(self.height,self.soil+.022)
        self.eligible&=(self.clearance>.036)

def kerb(site,lod):
    """Three courses, two returns. Ease exposed arrises and bed each end."""
    if site.verge.name!='hollow':return
    rim=Sheet(57)
    w=STRIP
    half=w*.5
    x=WEST_EDGE+half
    runs=[((x,SOUTH),(x,-.141),.959),((x,-.141),(x,.312),1.036),((x,.312),(x,NORTH),1.002),
          ((WEST_EDGE+w,SOUTH+half),(-.384,SOUTH+half),.998),
          ((WEST_EDGE+w,NORTH-half),(-.215,NORTH-half),.969)]
    # Millimetre adjustments at the damp north end and the two returns.
    ends=((26.,26.),(26.,29.),(28.,27.),(25.,15.),(28.,17.))
    for j,(a,b,tone) in enumerate(runs):
        a,b=V(a),V(b)
        axis=(b-a).normalized()
        right=V((axis.y,-axis.x))
        mid=(a+b)*.5
        halfLen=(b-a).length*.5-.0015
        def point(east,north,height):
            pos=mid+right*east+axis*north
            return V((*pos,site.read(site.soil,*pos)+height))
        def face(p,q,r,s,k0,k1):
            # Separate normal charts on each plane of the cut stone.
            u=(q-p).length
            v=(r-q).length
            vertices=[]
            for xyz,st,tint in zip((p,q,r,s),((0.,0.),(u,0.),(u,v),(0.,v)),(k0,k0,k1,k1)):
                c=V((.449,.431,.389))*tone*tint
                vertices.append(rim.v(xyz,c,(st[0]+j*.37,st[1]+.61*j),2.+.183*j))
            rim.face(*vertices)
        prev=None
        for d,h,k0,k1 in ((-.002,-.028,.411,.576),(0.,-.003,.619,.954),(.003,0.,.971,1.)):
            row=[]
            for u,v in ((-1,-1),(1,-1),(1,1),(-1,1)):
                top=.001*ends[j][int(v>0)]+.00045*u*(j%3-1)
                z=h if d<0. or h>.0 else top+h
                row.append(point(u*(half-d),v*(halfLen-d),z))
            if prev is not None:
                for i in range(4):
                    face(prev[i-1],prev[i],row[i],row[i-1],k0,k1)
            prev=row
        face(*prev,1.,.973)
    yield '短缘石',rim
    if lod<2:
        # The swept open side remains empty. A few clumps survive at
        # the two ends, in the shadow of the stone and not on the walk.
        tufts=[(-.705,.676,.058),(-.693,.661,.042),(-.679,.674,.064),
               (-.615,.608,.033),(-.492,.538,.052),(-.473,.533,.038),
               (-.374,.638,.025),(-.351,.673,.062),(-.371,.652,.036),
               (-.763,-.474,.032),(-.783,-.487,.044),(-.79,-.465,.064),
               (-.816,.327,.043),(-.815,.038,.023)]
        yield '缝边草',reed(site,[(x,y,h,4843+i*17) for i,(x,y,h) in enumerate(tufts)],lod)



class Flare:
    """Sample the actual stem at the seam, in metre coordinates."""

    def __init__(self,source,name):
        from cook import format_v1
        # Elevation, yaw and scale of each planted instance. The root patch
        # is exported in metres at unit scale and without an instance yaw.
        height,turn,scale={
            'arch':(1.02502024,.243,1.341),
            'hollow':(.99488014,1.461,1.197),
            'brink':(1.00473523,2.881,1.214)
        }[name]
        path=source/f'qy-{name}-0.wlm'
        with path.open('rb') as f:
            magic,stride,count,indices,crc,*_=struct.unpack('<4sIIII6f',f.read(44))
            if (magic,stride)!=(b'WLM1',40):raise ValueError(path)
            payload=f.read()
        if len(payload)!=stride*count+4*indices or zlib.crc32(payload)!=crc:
            raise ValueError(f'Bad stem payload in {path}')
        v=np.frombuffer(payload,format_v1,count)
        t=np.frombuffer(payload,'<u4',indices,offset=count*stride).reshape(-1,3)
        v0=v[t[:,0]]
        mask=(v0['k']==32)&(v0['part']>=2.)&(v0['part']<3.)&(v0['p'][:,1]<.9)
        rows,faces=np.unique(t[mask].reshape(-1),return_inverse=True)
        v=v[rows]
        # Planting.inl stores angleAxis(-turn, Y). The engine's Y-up
        # corresponds to Z-up in the Blender east/north/height frame.
        rot=Matrix.Rotation(-turn,3,'Z')
        def native(x):return rot@V((x[0],-x[2],x[1]))
        self.p=[native(p)*scale+V((0,0,height)) for p in v['p']]
        self.n=[native(n).normalized() for n in v['n'].astype(float)]
        self.tint=[V(c[:3])/255.*(.72+.27*ease(.01,.43,y))/.99
                   for c,y in zip(v['c'],v['p'][:,1])]
        self.uv=[V((*uv,0)) for uv in v['uv']]
        self.faces=faces.reshape(-1,3)
        self.tree=BVHTree.FromPolygons(self.p,self.faces.tolist(),all_triangles=True)

    def join(self,sheet,start,rows,cols,axis):
        """Extend a band of the bole, then bend its frame along the root."""
        def at(r,c):return start+r*(cols+1)+c
        def vertex(r,c):return V(sheet.p[at(max(0,min(r,rows)),max(0,min(c,cols)))])
        outward=V((*axis,0.))
        reference=None
        for r in range(rows+1):
            for c in range(cols+1):
                i=at(r,c)
                p=vertex(r,c)
                dr=vertex(r+1,c)-vertex(r-1,c)
                dc=vertex(r,c+1)-vertex(r,c-1)
                geom=dr.cross(dc).normalized()
                hit,_,face,distance=self.tree.ray_cast(p+outward*.81,-outward,1.53)
                if hit is None:raise ValueError((p,axis))
                idx=self.faces[face]
                v=[self.p[j] for j in idx]
                def pull(data):
                    return barycentric_transform(hit,*v,*(data[j] for j in idx))
                n=pull(self.n).normalized()
                u,w,_=pull(self.uv)
                if reference is None:reference=w
                w-=2.88*round((w-reference)/2.88)
                d=distance-.81
                mix=ease(-.008,.103,d)
                base=pull(self.tint)
                # Registered bark inside. Beyond the shoulder continue
                # the grain in the outward direction, away from the axis.
                sheet.uv[i]=(u-.89*d,w)
                normal=n.lerp(geom,max(mix,ease(.356,-.169,n.dot(geom))))
                sheet.normals[i]=tuple(normal.normalized())
                sheet.colors[i]=tuple(base.lerp(V(sheet.colors[i][:3]),mix))+(1.,)

# Azimuth in degrees, collar radius at 1 cm, exposed reach, width,
# rise below the stem and sideways sweep in metres. The high points
# are taken from the radial survey. Only selected ridges break turf.
ROOTS={
    'arch':((45,.69,.254,.133,.197,.067),(111,.80,.381,.194,.233,-.096),
            (167,.82,.332,.227,.206,.091),(212,.693,.178,.133,.146,-.044),
            (225,.78,.491,.176,.204,.076),(286,.80,.268,.218,.193,-.089),
            (344,.68,.327,.154,.167,-.091)),
    'brink':((15,.62,.361,.163,.205,.112),(75,.74,.233,.198,.171,.051),
             (117,.74,.381,.128,.163,-.106),(134,.72,.168,.114,.107,.055),
             (195,.71,.274,.215,.166,.081),(254,.67,.439,.185,.235,-.049),
             (315,.71,.422,.218,.198,.168)),
    'hollow':((36,.70,.264,.145,.131,.061),(97,.61,.287,.155,.155,-.039),
              (277,.69,.236,.164,.153,.056),(334,.67,.391,.14,.176,.118)),
}

INSET=.222

def sweep(t,reach,width,turn,phase):
    d=t*(INSET+reach)
    path=turn*(t*t+.213*sin(6.283*t))+.012*t*sin(10.*t+phase)
    span=.5*width*(1.-.81*t**1.26)*(1.+.108*sin(11.*t+phase))
    span*=1.-.568*ease(.267,.753,t)
    return d,path,span

def scatter(site):
    """Respect woody toes without re-seeding the rest of the bed."""
    stone,litter,grass,herbs=distribution(site)
    ribs=ROOTS.get(site.verge.name,())
    if not ribs:return stone,litter,grass,herbs
    gap=np.full_like(site.e,3.)
    for i,(angle,radius,reach,width,rise,turn) in enumerate(ribs):
        a=radians(angle)
        u,v=cos(a),sin(a)
        for t in np.linspace(0.,.714,37):
            d,offset,span=sweep(t,reach,width,turn,1.376*i+.762)
            x,y=(radius-INSET+d)*u-offset*v,(radius-INSET+d)*v+offset*u
            gap=np.minimum(gap,np.hypot(site.e-x,site.n-y)-span*.904)
    # Surface litter collects in the low channel flanking each root.
    # Do not grow the bedding through the paving or a finished stone.
    close=ease(.141,-.012,gap+.027*site.grit)
    pocket=close*ease(.016,.082,site.clearance)*ease(-.002,.023,site.reach)
    site.weight=np.maximum(site.weight,.931*pocket)
    site.moist=np.maximum(site.moist,.811*pocket)
    site.height+=pocket*(.004+.0038*site.grit)
    if site.verge.name=='hollow':
        # The paving has a kerb. On the lawn let a thin margin of existing
        # turf merge into the loam without an exposed vertical skirt.
        apron=ease(.071,.165,site.old)*ease(-.006,.052,site.edge)
        band=site.reach>.044
        distance=field(~band)-field(band)
        cover=ease(-.037,.076,distance)
        site.weight*=1.-apron*(1.-cover)
        bank=.011*ease(-.027,.115,distance)-.0045*ease(.012,-.091,distance)
        eased=bank+ease(.031,.116,distance)*(site.height-site.soil-bank)
        site.height+=apron*(eased-(site.height-site.soil))
        # Extend the signed clip distance by up to 98 mm in the blend.
        # Its upper bound in metres rises from -.989 to .011 across
        # the apron. This leaves the original 15 mm cut under the kerb.
        extension=np.minimum(apron-.989,distance+.098)
        site.reach=np.maximum(site.reach,extension)
        # A short spent shoot lies on bare loam. At a mown margin it
        # settles below the grass tips, out of view.
        rim=apron*(1.-ease(.0,.053,distance))
        litter=[q for q in litter if site.read(rim,*q[:2])<.642]
        stone=[q for q in stone if site.read(rim,*q[:2])<.774]
    def left(x,y):return site.read(gap,x,y)
    def fringe(rows):
        # Preserve the original clumps where there is room. Near
        # wood a shorter arch leaves space for the blade to swing.
        for x,y,h,seed in rows:
            room=(left(x,y)-.009)*.894
            if room>=.019:yield x,y,min(room,h),seed
    stone=[q for q in stone if left(*q[:2])>=1.19*q[2]]
    litter=[q for q in litter if left(*q[:2])>=.47*q[3]]
    return stone,litter,list(fringe(grass)),list(fringe(herbs))

def flutes(site,lod,paint,source):
    name=site.verge.name
    if name not in ROOTS:return
    if 32 not in paint.materials:
        material=paint.materials[57].copy()
        material.name='根际 • 木质'
        material['wl_kind']=32
        material.roughness=.794
        paint.materials[32]=material
    stem=Flare(source,name)
    sheet=Sheet(32)
    tone=V((.248,.201,.161) if name=='arch' else (.269,.209,.163))
    cols=(10,6,4)[lod]
    rows=(17,9,5)[lod]
    for number,(angle,radius,reach,width,rise,turn) in enumerate(ROOTS[name]):
        a=radians(angle)
        axis=V((cos(a),sin(a)))
        lateral=V((-axis.y,axis.x))
        phase=1.376*number+.762
        start=len(sheet.p)
        past=None
        for i in range(rows+1):
            t=i/rows
            d,path,span=sweep(t,reach,width,turn,phase)
            centre=axis*(radius-INSET+d)+lateral*path
            arch=rise*(1.-t)**1.94+.029-.093*t**3
            line=[]
            for j in range(cols+1):
                f=2.*j/cols-1
                s=sin(f*1.33)
                x,y=centre+lateral*s*span
                # Both shoulders and the end return into the bed. The
                # furrow follows the root and does not cut across the grain.
                w=sin(8.*s+phase+.47*sin(7.*t))
                # A narrow toe needs a shallower shoulder. Once its
                # centre is underground the cross-section stays convex.
                shoulder=min(.073+.037*t,1.07*span)
                z=arch+max(.006,arch)*((1.-s*s)**.735-1.)-shoulder*s*s
                z+=min(1.,span/.027)*(.004*w+.006*sin(13.*t+phase+s))
                h=site.read(site.soil,x,y)+z
                tint=tone*(.754+.172*(1.-abs(s))+.051*w)
                moss=.31*ease(.09,.014,z)*ease(-.45,.25,site.read(site.grit,x,y))
                tint=tint.lerp(V((.226,.266,.108)),moss)
                line.append(sheet.v((x,y,h),tint,(phase*.7+d,.37*number+.55*width*f),2.263))
                if past is not None and j:sheet.face(past[j-1],line[j-1],line[j],past[j])
            past=line
        stem.join(sheet,start,rows,cols,axis)
    yield '浅露根肋',sheet

def detail(site,lod,paint,source):
    yield from kerb(site,lod)
    yield from flutes(site,lod,paint,source)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('textures',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--profiles',type=Path,default=here)
    parser.add_argument('--meshes',type=Path,default=here.parents[2]/'assets'/'studio'/'botany')
    sys.path.insert(0,str(here.parents[2]/'tools'/'studio'))
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    build(args,filename='WestVerge.blend',title='曲院 · 隔岸与檐后树脚',datum=DATUM,
          styles=WEST,site_class=Plot,scatter=scatter,detail=partial(detail,source=args.meshes))

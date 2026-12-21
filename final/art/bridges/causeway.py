"""Author a local causeway master. Never regenerates an existing edited .blend.

Blender -t 1 -b --python-exit-code 1 -P causeway.py -- out/yadi.blend yadi PATH_TO_WENKAI_MEDIUM
"""
from pathlib import Path
import sys,csv,math,random,hashlib
HERE=Path(__file__).resolve().parent
if str(HERE) not in sys.path:sys.path.insert(0,str(HERE))
import bpy
from stonework import (Shell,startup,group,empty,camera,sunlight,destination,save,finish,
                       projected,patina,patina_group)
from survey_routes import bridges,KEYS
from masonry import divisions,voussoir,intrados,dress,radial,arc

NAME={'yingbo':'映波橋','suolan':'鎖瀾橋','wangshan':'望山橋','yadi':'壓堤橋',
      'dongpu':'東浦橋','kuahong':'跨虹橋','duan':'斷橋','jindai':'錦帶橋',
      'changqiao':'長橋','yudai':'玉帶橋'}


def area(loop):
    return sum(loop[i-1][0]*p[1]-p[0]*loop[i-1][1] for i,p in enumerate(loop))*.5


def clean(poly,tol=.001):
    """Discard coincident or collinear cuts before building the block returns."""
    old=len(poly)+1
    while len(poly)>=3 and len(poly)<old:
        old=len(poly)
        for i,b in enumerate(poly):
            a,c=poly[i-1],poly[(i+1)%len(poly)]
            if math.dist(a,b)<tol or abs(area([a,b,c]))<1.e-6:
                del poly[i]
                break
    if len(poly)<3 or abs(area(poly))<.00008:return []
    return poly


def clip(poly,x,sense):
    if not poly:return poly
    result=[]
    start=poly[-1]
    for end in poly:
        d0,d1=sense*(start[0]-x),sense*(end[0]-x)
        if (d0<0.)!=(d1<0.):
            result.append((x,start[1]+(end[1]-start[1])*d0/(d0-d1)))
        if d1>=0.:result.append(end)
        start=end
    return result


def fascia(shell,outline,back,front,face,edge,tone,seed,edge_size=.006,broken=False):
    """Joint cut on the front only. Square UV per block for Stone 58."""
    pts=clean(list(outline))
    if not pts:return
    n=len(pts)
    s=1 if front>back else -1
    x0,x1=min(x for x,y in pts),max(x for x,y in pts)
    y0,y1=min(y for x,y in pts),max(y for x,y in pts)
    if min(y1-y0,x1-x0)<.012:return
    cx=sum(x for x,y in pts)/n
    cy=sum(y for x,y in pts)/n
    roll=min(edge_size,.13*(x1-x0),.13*(y1-y0))
    rim=[]
    shade=[]
    for i,(x,y) in enumerate(pts):
        # A single affine inset keeps the cut over the sloping coping
        # simple even when the last two vertices lie only a few mm apart.
        r=roll*(.99+.27*math.sin(seed))
        rim.append((x+(cx-x)*2*r/(x1-x0),y+(cy-y)*2*r/(y1-y0),front))
        shade.append(tone*(1+.032*math.sin(1.75*seed+1.46*i)))
    a=shell.line([(x,y,back) for x,y in pts],tone*.78)
    b=shell.line([(x,y,front-s*roll) for x,y in pts],tone*.889)
    c=shell.line(rim,tone)
    for j,v in zip(c,shade):shell.col[j]=(v,v,v)
    shell.face(a,edge)
    shell.stitch(a,b,edge)
    shell.stitch(b,c,edge)
    if (broken and len(pts)==4 and y1-y0>.173 and x1-x0>.296 and
            all(x in (x0,x1) and y in (y0,y1) for x,y in pts)):
        from duan import retouch
        retouch(shell,c,face,tone,seed,s)
        return
    uv=None
    if face.get('wl_part')==58:
        uv=[((x-x0)/(x1-x0),(y-y0)/(y1-y0)) for x,y,z in rim]
    shell.face(c,face,uv)


def keyframe(holder,name,where,params):
    o=empty(holder,name,where)
    for k,v in params.items():o[k]=v
    return o


class Crossing:
    def __init__(self,key,font):
        self.key=key
        self.s=bridges()[key]
        self.index=KEYS.index(key) if key in KEYS else 9
        self.su=self.index<6
        self.duan=key=='duan'
        self.sunset=key=='changqiao'
        self.ff=font
        self.seed=2371+self.index*631
        self.rng=random.Random(self.seed)
        self.scene=startup(NAME[key],(self.s.center[0],0,self.s.center[1]),self.s.unit)
        names=['券脸与拱腹','斜接石与承台','桥面、压顶与排水','栏槛、望柱与题名','底脚与草岸',
               '望柱石雕 · 源网格','柱头 · 关联预览','通船、步面、透空与实机视角']
        self.cols=[group(self.scene.collection,'%02d · '%(i+1)+n,(i%8)+1) for i,n in enumerate(names)]
        self.col0,self.col1,self.col2,self.col3,self.col4,self.studio,self.preview,self.guide=self.cols
        self.sculpt_pat=patina_group()
        self.palette()
        self.w=self.s.w
        self.r=self.s.r
        self.scale=.76 if self.sunset else 1.
        self.crown=self.s.height+(.49 if self.sunset else .815)
        self.flat=.97*self.scale
        self.half=self.s.half
        self.foot=self.s.spring
        self.ring=(.558 if self.duan else .239 if self.sunset else
                   (.398,.387,.386,.425,.419,.462)[self.index])
        self.crossings()
        self.limit=25. if self.duan else self.s.length*.5
        self.left=.94*self.scale
        n=max(1,round((self.limit-self.left)/(1.9 if self.su else 2.13)))
        right=[self.left+(self.limit-self.left)*i/n for i in range(n+1)]
        self.cols_x=[-d for d in right[::-1]]+right
        self.zpost=self.w-.035*self.scale
        self.post_y=.912 if self.su else .718*self.scale
        self.zskin=self.w-.068
        self.topcut=.209 if not self.sunset else .175
        self.spouts=[q for q in (self.r+1.06,self.limit-.71) if q<self.half-.52]
        if self.duan:
            import duan
            duan.palette(self)
            self.spouts=[4.11,10.75,17.19,24.29]
        if self.sunset:
            import changqiao
            changqiao.palette(self)
        self.apron_radius=self.r+self.ring+.0065

    def palette(self):
        # Restrained individual lithologies, before water, patina and bounced light.
        i=self.index%6
        self.stone=finish('暗灰 · 夹砂', '84796f' if self.duan else '8a867c')
        self.mortar=finish('湿勾缝 · 内底','514f48')
        self.grout=finish('顺坡地栿 · 下缝','69645c')
        self.vault=finish('拱腹反光','afa99d' if self.duan else 'b29f89',.81,4,60)
        self.face=finish('券石主面','92867c' if self.duan else
                     ('a7a096','aa9b8d','b39d87','af9980','a3917f','918f8a')[i],.83,4,59)
        self.course=finish('墙石 · 顺丁','997f70' if self.duan else
                     ('8b8175','94887a','998570','a38b74','937e68','827b71')[i],.83,4,58)
        self.bond=finish('墙石 · 长砌面','907569' if self.duan else
                     ('8c8379','8c7f77','928578','9d8876','9b856d','868075')[i],.8)
        self.damp=finish('低岸石 · 濡水','64614f',.68)
        self.moss=finish('苔层 · 出水','5e6240',.91,15,241)
        self.kerb=finish('挑沿与分水','988f80')
        self.slab=finish('路心定尺','898581' if self.duan else '96938a',.81,4,64+self.s.w)
        self.seam=finish('路缝底','625e59',.88,4,64+self.s.w)
        self.rail=finish('望柱 · 温白','888176' if self.duan else
                        ('acaca0','aeaa9f','b5b5a9','bab9b4','b6b4a7','a29e92')[i],.71,4,-71)
        self.echo=finish('浅錾 · 归边','aba89f',.74,4,-71)
        self.title=finish('阳刻 · 留石','c9c4bc',.66,4,-71)
        self.inset=finish('压边 · 凹地','948e81',.76,4,-71)
        self.cut=finish('浅槽 · 石阴','766f61',.73,4,-71)
        self.dark=finish('退缝 · 湿底','49483f')
        self.hatch=finish('包角铜','706046',.52,9)
        self.light=finish('地脚灯','ffd299',.51,12)

    def crossings(self):
        n=max(7,math.ceil(self.half/(2.3*self.scale)))
        self.cuts=[0.]+arc(self.flat,self.half,n)
        def ht(x):
            t=max(0.,(x-self.flat)/(self.half-self.flat))
            return self.crown-(self.crown-self.s.grade)*t*(1.21-.21*t)
        self.ht=[ht(x) for x in self.cuts]

    def deck(self,x):
        x=abs(x)
        for i,hi in enumerate(self.cuts[1:]):
            if x<=hi:
                t=(x-self.cuts[i])/(hi-self.cuts[i])
                return self.ht[i]+(self.ht[i+1]-self.ht[i])*t
        return self.s.grade

    def xmax(self,y):
        y+=self.topcut
        if y>=self.crown-.00001:return self.flat
        for i in range(1,len(self.ht)-1):
            if self.ht[i+1]<=y:
                t=(self.ht[i]-y)/(self.ht[i]-self.ht[i+1])
                return self.cuts[i]+(self.cuts[i+1]-self.cuts[i])*t
        return self.half

    def put(self,col,shell,name,layer,bevel=0.,seg=1,gn=0.,pivot=None,closed=True):
        if not shell.f:return None
        o=shell.make(col,NAME[self.key]+' · '+name,self.key+'-'+layer if layer else '',bevel,seg,
                     pivot=pivot,closed=closed)
        if gn:patina(o,self.sculpt_pat,gn)
        return o

    def casing(self):
        r=self.r+(.073 if self.duan else .014)
        body=Shell()
        b=min(-.55,self.foot-.12)
        arch=[radial(t,r,self.foot,0.)[:2] for t in arc(-math.pi/2,math.pi/2,92)]
        top=[(k*x,self.deck(x)-.113) for k in (1,-1)
             for x in (self.cuts[:0:-1] if k>0 else self.cuts[1:])]
        # Split into transverse strips. The end-cap UV remains a metric
        # projection while the visible, curved shell gets its own arc length.
        poly=[(-self.half,b),(-r,b),*arch,(r,b),(self.half,b),*top]
        body.extrude(poly,-self.zskin,self.zskin,self.mortar)
        self.put(self.col0,body,'实腹与退缝底 · 承拱','s')
        # Front and back springers. Coursed stone that intersects the lake
        # continues below the datum, never a water-level disk.
        for side in (-1,1):
            back=self.zskin-.021
            shell=Shell()
            for sign in (-1,1):
                x=self.r*sign
                if self.foot>-.45:
                    shell.block(x,x+sign*self.ring,-.523,self.foot-.001,
                                side*back,side*(self.w+.021),self.stone,.73)
                    if side<0:
                        shell.block(x,x+sign*.116,-.511,self.foot,-self.zskin,self.zskin,
                                    self.damp,.84)
            self.put(self.col0,shell,'拱脚 · 竖衬','s')
        bstart=-.53
        n=1+max(0,int((self.foot+.26)/.311))
        levels=arc(bstart,self.foot,n)
        for side in (-1,1):
            shell=Shell()
            for sign in (-1,1):
                for i,(lo,hi) in enumerate(zip(levels,levels[1:])):
                    x=self.r*sign
                    shell.block(x-.004*sign,x+sign*(self.ring-.005),lo+.004,hi-.004,
                                side*(self.w+.018),side*(self.w+.057),
                                self.damp if hi<.184 else self.stone,.77+min(.29,.24*hi))
            self.put(self.col0,shell,'承压墩石 · 没水','m',.007,1,.48)
        if self.foot>.024:
            self.lining(levels)

    def lining(self,levels):
        # Continue the curved barrel's coordinates down the springers.
        # A flat, dark slab here would interrupt the water-bounce field.
        shell=Shell()
        rng=random.Random(self.seed+81)
        for k in (-1,1):
            for i,(lo,hi) in enumerate(zip(levels,levels[1:])):
                if hi<-.05:continue
                a=-self.w-.035
                while a<self.w:
                    b=a+rng.uniform(.781,1.252) if a>-self.w or i%2 else a+.558
                    if b>self.w-.326:b=self.w+.035
                    first,last=a+.004,b-.004
                    low,high=lo+.005,hi-.005
                    depth=.007
                    tone=rng.uniform(.885,1.074)*(.901+.08*abs(a+b)*.5/self.w)
                    rings=[]
                    for delta,r,t in ((.042,0.,.66),(-.002,0.,.793),(-.008,depth,1.)):
                        rings.append(shell.line([(k*(self.r+delta),y,z) for z,y in
                              ((first+r,low+r),(last-r,low+r),(last-r,high-r),(first+r,high-r))],
                              tone*t))
                    shell.face(rings[0],self.mortar)
                    shell.stitch(rings[0],rings[1],self.mortar)
                    shell.stitch(rings[1],rings[2],self.stone)
                    uv=[(shell.v[j][2]/self.w, (math.pi*self.r if k==1 else 0.)+
                           k*(self.foot-shell.v[j][1])) for j in rings[-1]]
                    shell.face(rings[2],self.vault,uv)
                    a=b
        self.put(self.col0,shell,'起拱线 · 贴水回砌','d',gn=.331)

    def vaults(self):
        if self.duan:
            import duan
            duan.masonry(self)
            return
        count=(25,23,21,25,23,25)[self.index%6]
        if self.sunset:count=17
        rnd=self.rng
        widths=[rnd.uniform(.87,1.126) for j in range(count)]
        widths[count//2]=1.32
        widths[0]=1.105
        widths[-1]=1.145
        if self.key=='kuahong':widths=[1.]*count
        bands=divisions(widths)
        self.bands=bands
        for side in (-1,1):
            shell=Shell()
            chisel=[]
            for j,(a,b) in enumerate(bands):
                colour=.97+.079*math.sin(5.72*j+.855*self.index)+rnd.uniform(-.031,.024)
                # The arris is proud of the facing and recedes behind the key.
                seq=voussoir(shell,self.foot,self.r,self.ring,a,b,
                    side*(self.zskin-.017),self.w-self.zskin+.077+rnd.uniform(-.010,.016)+
                    (.021 if j==count//2 else 0.),self.face,self.stone,
                    colour,loops=4,bevel=rnd.uniform(.0075,.013),gap=rnd.uniform(.0065,.012))
                if j%4!=1:
                    u=seq[3 if (j+self.index)%3 else 7]
                    chisel.append((u,(-.0017*math.sin(j*1.98),.0019*math.cos(j*2.065),
                                       -side*rnd.uniform(.0015,.0043))))
            o=self.put(self.col0,shell,'券脸 · '+('东' if side>0 else '西'),'m',gn=.32)
            dress(o,chisel)
        # Continuous clearance lining in the base. The face is slightly
        # behind the arris, so part 60 gets uninterrupted light at all tiers.
        shell=Shell()
        for a,b in bands:
            intrados(shell,self.foot,self.r+.0026,self.w,a,b,-self.w+.054,self.w-.054,
                      self.vault,self.mortar,.853,loops=3,gap=.0045,bevel=.0048,
                      radial_caps=self.key=='suolan')
        self.put(self.col0,shell,'拱内底 · 水光','s')
        barrel=Shell()
        rows=max(3,int(2*self.w/.85))
        for j,(a,b) in enumerate(bands):
            cuts=arc(-self.w+.038,self.w-.038,rows)
            for i in range(1,len(cuts)-1):
                if self.key!='kuahong':
                    cuts[i]+=(-1 if j%2 else 1)*.16+rnd.uniform(-.049,.049)
            for za,zb in zip(cuts,cuts[1:]):
                reach=abs((za+zb)*.5/self.w)
                tone=(.803+.213*reach)*rnd.uniform(.903,1.077)
                intrados(barrel,self.foot,self.r-.009,self.w,a,b,za,zb,
                          self.vault,self.mortar,tone,loops=2,gap=.008,bevel=.004)
        self.put(self.col0,barrel,'贴拱内衬 · 错缝','d')

    def facing(self):
        # Horizontal beds are cut onto the curved *outside* of the ring.
        # Both aprons continue to their true edge even below the soil.
        r=self.apron_radius
        rng=self.rng
        crown=self.foot+r
        y=-.298
        heights=[y]
        while y+.446<crown:
            y+=rng.uniform(.273,.359)
            heights.append(y)
        if crown-y<.12:heights.pop()
        heights.append(crown)
        if self.crown-self.topcut-crown>.041:heights.append(self.crown-self.topcut)
        def lowx(y):
            if y<self.foot:return r
            return math.sqrt(max(0.,r*r-(y-self.foot)**2))
        for face in (-1,1):
            for side in (-1,1):
                blocks=Shell()
                for j,(ya,yb) in enumerate(zip(heights,heights[1:])):
                    lo,hi=ya+.004,yb-.004
                    left=[lo,hi]
                    if self.foot>lo and self.foot<hi:left.append(self.foot)
                    if lo<crown:
                        left.extend(arc(max(lo,self.foot),hi,5)[1:-1] if self.foot<hi else [])
                    right=[lo,hi]+[y-self.topcut for y in self.ht if lo<y-self.topcut<hi]
                    row=[(lowx(y),y) for y in sorted(set(left))]
                    row.extend([(self.xmax(y),y) for y in sorted(set(right),reverse=True)])
                    cl=min(x for x,y in row)
                    end=max(x for x,y in row)
                    if end<cl+.016:continue
                    while cl<end-.011:
                        if self.duan:
                            cr=cl+rng.uniform(.549,1.145) if cl<19. else cl+rng.uniform(.866,1.488)
                        else:cr=cl+rng.uniform(.745,1.174)
                        if end-cr<.354:cr=end
                        pts=clip(clip(row,cl+.005,1),cr-.005,-1)
                        if pts:
                            front=self.w+rng.uniform(-.014,.014)
                            tone=rng.uniform(.86,1.122)*(.653 if hi<.168 else .826 if hi<.49 else 1.)
                            stone=self.course if math.sin(cr*57.12+2.716*j)>.16 else self.bond
                            if self.duan:
                                slot=rng.randrange(6) if rng.random()>.042 else rng.choice((6,7))
                                tone=1.+.795*(tone-1.)
                                stone=self.wall_colours[slot]
                            fascia(blocks,[(side*x,y) for x,y in pts],face*(self.zskin-.009),
                                   face*front,stone,self.stone,tone,side*j+2.64*cr,.0087,
                                   self.duan and cr<19.)
                        cl=cr
                self.put(self.col1,blocks,('东' if face>0 else '西')+('北' if side>0 else '南')+
                         ' · 逐块斜接','m',gn=.5)
        self.mergers()

    def mergers(self):
        # Distinct stone-and-soil transition for each side of the bridge,
        # measured against the engine's original bathymetry.
        lookup={}
        for row in csv.DictReader((HERE/'shore.csv').open()):
            if row['bridge']==self.key and row['z0_ground']:
                lookup[int(row['along']),int(row['side'])]=float(row['z0_ground'])
        for (side,k),d in lookup.items():
            if d>self.half-.6:continue
            shell=Shell()
            rng=self.rng
            low=max(self.apron_radius+.007,d-.86)
            high=min(self.half-.1,d+1.41)
            if self.key=='dongpu':
                low,high=((3.383,4.552) if side<0 else (7.32,9.79))
            # Each small return has an independent battered profile. The
            # overlap sits inside the bank and is never visible in the bore.
            for j in range(4):
                stop=min(high,d+.735+j*.174)
                if self.key=='dongpu':stop=high
                x=low+rng.uniform(.007,.098)+(rng.uniform(.061,.36) if j==3 else 0.)
                while x<stop-.112:
                    end=min(stop,x+rng.uniform(.294,.612))
                    if stop-end<.225:end=stop
                    y=-.263+.288*j+rng.uniform(-.028,.018)
                    z=self.w+rng.uniform(.187,.306)-.031*j
                    rise=rng.uniform(.236,.30) if j==3 else rng.uniform(.254,.353)
                    lean=rng.uniform(-.063,.059)
                    c0,c1=rng.uniform(.011,.035),rng.uniform(.01,.041)
                    profiles=[]
                    for v,r in [(y,.833),(y+.057,1.),(y+rise*.823,.964),(y+rise,.823)]:
                        c=.5*(x+end)
                        pts=[(x+c0,-.084),(end-c1,-.084),(end,.029),(end-c1,z-self.w-.05),
                             (end-.083,z-self.w),(x+.068,z-self.w+.013),(x,z-self.w-.038),(x+.008,-.016)]
                        profiles.append([(side*(c+(a-c)*r),min(.859,v-b*.087+lean*(a-c)/(end-x)),k*(self.w+b*r))
                                         for a,b in pts])
                    rock=self.moss if j==1 and math.sin(x*4.)>.035 else self.damp if j<2 else self.stone
                    shell.loft(profiles,rock,rng.uniform(.74,1.16))
                    x=end+.003
            self.put(self.col4,shell,'插土压石 · '+str((side,k)),'d',gn=.74)

    def deckwork(self):
        base,tiles=Shell(),Shell()
        w=self.w-.235
        base.loft([[(x,self.deck(x)+dy,z) for z,dy in
                    ((-w,-.197),(w,-.197),(w,-.009),(-w,-.009))]
                    for x in [-v for v in self.cuts[:0:-1]]+self.cuts],self.seam)
        if self.duan:
            import duan
            duan.road(self,tiles)
        for side in (() if self.duan else (-1,1)):
            for i,(a,b) in enumerate(zip(self.cuts,self.cuts[1:])):
                n=max(2,int((b-a)/.446))
                for j in range(n):
                    x=a+j*(b-a)/n+.0036
                    u=a+(j+1)*(b-a)/n-.0036
                    p=self.deck(x)
                    q=self.deck(u)
                    split=self.rng.uniform(-.252,.237)
                    for z0,z1 in ((-w-.006,split-.005),(split+.005,w+.006)):
                        c=self.rng.uniform(.965,1.043)
                        r=.0046
                        shellpts=[[(x*side,p-.029,z0),(u*side,q-.029,z0),
                                   (u*side,q-.029,z1),(x*side,p-.029,z1)],
                                  [(x*side,p+.001,z0),(u*side,q+.001,z0),
                                   (u*side,q+.001,z1),(x*side,p+.001,z1)],
                                  [((x+r)*side,p+.007,z0+r),((u-r)*side,q+.007,z0+r),
                                   ((u-r)*side,q+.007,z1-r),((x+r)*side,p+.007,z1-r)]]
                        tiles.loft(shellpts,self.slab,c)
        self.put(self.col2,base,'桥面承重板','s')
        self.put(self.col2,tiles,'桥心 · 横铺与分缝','d')
        self.borders()

    def borders(self):
        # Two slots in each apron return through the lower moulding.
        shell,kerb,slots=Shell(),Shell(),Shell()
        for k in (-1,1):
            gates=self.spouts
            cuts=sorted(self.cuts+[a+t for a in gates for t in (-.064,.064)])
            cuts=[-v for v in cuts[:0:-1]]+cuts
            sweeps={}
            for a,b in zip(cuts,cuts[1:]):
                    dry=not any(abs(abs((a+b)*.5)-q)<.0639 for q in gates)
                    def profile(obj,shape,mat,tint=1.):
                        blocks=sweeps.setdefault((obj,tuple(shape),mat,tint),[])
                        if not blocks or blocks[-1][-1]!=a:blocks.append([a])
                        blocks[-1].append(b)
                    profile(shell,[(-.238,-.238),(.049,-.238),(.052,-.178),(.096,-.17),
                                (.096,-.13),(-.238,-.13)],self.stone)
                    if dry:
                        profile(shell,[(-.254,-.148),(.122,-.148),(.148,-.118),(.148,.007),
                                       (.13,.026),(-.196,.026),(-.219,.008),(-.254,.008)],self.kerb)
                        profile(kerb,[(.075,-.185),(.097,-.182),(.097,-.164),(.075,-.156)],self.grout)
                    else:
                        profile(shell,[(-.243,-.066),(.148,-.066),(.148,.01),
                                       (.13,.026),(-.224,.026),(-.243,.012)],self.kerb,.89)
                        profile(slots,[(-.238,-.152),(.192,-.152),(.182,-.126),
                                       (-.242,-.105)],self.damp)
                        profile(slots,[(-.249,-.128),(-.184,-.133),(-.184,-.052),
                                       (-.249,-.061)],self.dark)
                    # Run the drain against the lower rail. The outer slope and
                    # wet line return into the open socket below the coping.
                    profile(kerb,[(-.308,.001),(-.273,-.004),(-.239,.013),
                                    (-.24,.022),(-.272,.008),(-.308,.011)],self.grout,.82)
            for (obj,shape,mat,tint),groups in sweeps.items():
                for line in groups:
                    obj.loft([[(x,self.deck(x)+h,k*(self.w+z)) for z,h in shape]
                                for x in line],mat,tint)
        self.put(self.col2,shell,'挑檐 · 退栿与槽口','s')
        self.put(self.col2,kerb,'承露与滴水','d')
        self.put(self.col2,slots,'出水口 · 下翻唇','f')

    def guides(self):
        origin=keyframe(self.guide,'工作轴 · m',(0,0,0),dict(clear=self.s.aperture,
                     width=self.s.width,bridge=self.key,top=self.crown))
        origin['source']='BRIDGE_SURVEY.md'
        self.scene.camera=camera(self.guide,'全桥 · 诊断',
                (-self.r*.78,1.83,self.w+self.r*4.07),(.19,self.crown*.58,.02),38)
        camera(self.guide,'水线斜接',(self.r-.36,.77,self.w+2.107),
               (self.r+.404,self.foot+.88,self.w-.137),49)
        camera(self.guide,'拱内仰视',(-.36,.73,-self.w+.421),(.63,self.s.height-.76,.61),62)
        z=self.zpost
        camera(self.guide,'题名 · 正读',(.35,self.crown+.832,z-2.273),(0,self.crown+.428,z),39)
        for name,p in [('正',(.91,1.18,z-.742)),('背',(.945,1.228,z+.737)),
                       ('转角',(1.521,1.245,z-.619))]:
            camera(self.guide,'望柱 · '+name,(p[0],self.crown+p[1],p[2]),
                   (.94,self.crown+1.098,z),44)
        sunlight(self.guide,(-.54,.87,.67))
        # Collision proxies are deliberately not exported.
        clearance=Shell()
        for a,b in zip(self.cuts,self.cuts[1:]):
            for k in (-1,1):
                clearance.course(a*k,b*k,self.deck(a),self.deck(b),0.,
                                 [(-self.w,0),(-self.w,-.016),(self.w,-.016),(self.w,0)],self.stone)
        self.put(self.guide,clearance,'步道代理 · 连续坡',None).hide_set(True)

    def build(self):
        self.casing()
        self.vaults()
        self.facing()
        self.deckwork()
        if self.duan:from duan import rail
        elif self.sunset:from changqiao import rail
        else:from balustrade import rail
        rail(self)
        self.guides()

if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    dest=destination()
    B=Crossing(args[1],args[2] if len(args)>2 else '')
    B.build()
    save(dest,(0.,B.crown*.58,0.),min(27.,B.half*1.17),(-4,2.8,7))

"""Curved Jiangnan tile roofs, expressed as faceted sheets on shared hip curves.

The rolled courses stay parallel to gravity flow. Their lengths change as they
approach an inclined hip. They do not converge into a fan at the summit.
"""
from __future__ import annotations
from dataclasses import dataclass
from math import ceil, pi, sin, cos
from random import Random

from woodshop import (V, X, Y, Z, vector, FACADES, Bay, Stock, bowed, dist, repeat, profile,
                      OAK, FIR, CHERRY, CINNABAR, WALNUT, PAN, PLATES, TILE_FACE,
                      TILE_LIP, RIDGE, RIDGE_SEAM, CHISEL, FLASH, LIMEWASH, FINIAL, FOOT)


def span(n):
    return [i/n for i in range(n+1)]


def lift(u):
    s=max((abs(u)-.37)/.63,0.)
    return s*s*(.28+.72*s)


@dataclass
class Plane:
    row: Bay
    width: float  # all plan dimensions are half spans
    depth: float
    crown: float
    inset: float
    height: float
    curl: float
    hip_end: float=1.
    pitch_end: float=1.
    pitch_a: float=.485
    heel: float=2.4

    @property
    def run(self):return self.depth-self.inset

    def w(self,t):
        return self.width+(self.crown-self.width)*min(t/self.hip_end,1.)

    def at(self,x,t):
        a=t*self.pitch_end
        u=x/self.w(t)
        h=self.height*a*(self.pitch_a+(1.-self.pitch_a)*a)+self.curl*lift(u)*max(1-t/self.hip_end,0.)**self.heel
        return self.row(x,self.depth-t*self.run,h)

    def edge(self,t):
        return self.at(self.w(t),t)

    def clip(self,x):
        if abs(x)<self.crown:return 1.
        return min(1.,self.hip_end*(self.width-abs(x))/(self.width-self.crown))

    def body(self,part,offset=.129,n=30):
        # Matching normalized hip stations on adjacent sides prevent cracks.
        cuts=[t*self.hip_end for t in span(10)]
        if self.hip_end<1.:
            cuts.extend(self.hip_end+t*(1.-self.hip_end) for t in span(8)[1:])
        grid=[[self.at((2*s-1)*self.w(t),t) for s in span(n)] for t in cuts]
        soffit=[[p-Z*offset for p in r] for r in grid]
        arc=list(dist([r[n//2] for r in grid]))
        uv=[[(s,p.dot(self.row.u)) for p in r] for s,r in zip(arc,grid)]
        part.s.patch(grid,PAN,soft=True,uv=uv)
        part.m.patch(soffit,WALNUT,soft=True,flip=True,uv=uv)
        part.s.patch([soffit[0],grid[0]],TILE_FACE,soft=True)
        if self.inset>.01:
            part.m.patch([grid[-1],soffit[-1]],OAK,soft=True)
        # The fascia is set back so that the round ends project in front.
        outer=self.row.n
        edge=grid[0]
        bowed(part.m,[p-.048*outer-.127*Z for p in edge],.093,.097,CINNABAR,-outer)
        bowed(part.d,[p-.016*outer-.173*Z for p in edge],.042,.031,CHERRY,-outer)
        bowed(part.d,[p-.196*outer-.187*Z for p in edge],.088,.093,OAK,-outer)

    def apron(self,part,cut):
        # Pale hydraulic lime bed at the foot of the upper chamber.
        grid=[[self.at((2*s-1)*self.w(t),t)+Z*(.07+.018*z) for s in span(16)]
              for z in span(4) for t in (cut+z*(1-cut),)]
        part.m.patch(grid,FLASH,soft=True)
        part.m.patch([[p-.078*Z for p in grid[0]],grid[0]],RIDGE,soft=True)
        for z in (.04,.71):
            t=cut+z*(1-cut)
            a=self.at(-self.w(t),t)+.084*Z
            b=self.at( self.w(t),t)+.084*Z
            if abs(a.z-b.z)<.02:
                part.d.beam(a,b,.048,.042,TILE_LIP,edge=.008)

    def tiles(self,part,seed,spacing=.231,cut=1.,detail=True):
        rng=Random(seed)
        u,n=self.row.u,self.row.n
        count=max(3,round(self.width/spacing))
        pitch=self.width/count
        radius=.334*pitch
        straight=max(0,int(.34*count))
        # A bank of eave seals on the straight central span. Two GN sources
        # define the face and its raised return; the curved wings are fitted
        # separately. No instances are applied to the editable master.
        prototype=Stock()
        rim=Stock()
        def stop(stock,finish_stock,c,r,finish):
            tilt=(n+Z*.032).normalized()
            stock.spindle(c,[(-.061,r*.986),(.014,r),(.021,r*.925)],TILE_FACE,
                           axis=tilt,count=14,caps=2)
            if detail:
                finish_stock.spindle(c,[(.019,r*.89),(.026,r*.86),(.026,r*.73),(.019,r*.69)],
                                     finish,axis=tilt,count=14,caps=0)
        if straight:
            origin=self.at(-straight*pitch,0)+n*.067+Z*.002
            stop(prototype,rim,origin,radius,PLATES[0])
            for mesh,k in ((prototype,'m'),(rim,'f')):
                if not mesh.vertices:continue
                item=part.asset.put(mesh,part.title+' · 筒瓦当',k,origin)
                repeat(item,u*pitch,2*straight+1)
        for i in range(1-count,count):
            x=i*pitch
            t1=min(cut,self.clip(x))
            if t1<.015:continue
            finish=rng.choice(PLATES)
            r=radius*rng.uniform(.973,1.024)
            if abs(i)<=straight:r=radius
            lip=-.079/self.run*rng.uniform(.92,1.06)
            # Half-round roll: softly rounded with a small real rebate at
            # each overlap. End sections slide into the adjacent ridge bed.
            section=[(-cos(a*pi)*r, sin(a*pi)*r*1.06-.004) for a in span(6 if detail else 5)]
            steps=max(2,ceil(self.run*t1/.226))
            row=[]
            warms=[]
            weather=rng.random()<.071
            for j,s in enumerate(span(steps)):
                # A few settled mouldings and minute kiln variation, without
                # perturbing the architectural axis or the eave silhouette.
                swell=0. if j in (0,steps) else rng.uniform(-.0035,.0024)
                if weather and j==1:swell-=.006
                row.append([self.at(x+dx,lip+(min(cut,self.clip(x+dx))-lip)*s)+Z*(dz+swell)
                            for dx,dz in section])
                if j:warms.append(rng.choice(PLATES) if rng.random()<.32 else finish)
            part.d.patch(row,finish,soft=True,faces=warms)
            if abs(i)>straight or not straight:
                center=self.at(x,0)+n*(.067+rng.uniform(-.003,.003))+Z*.002
                stop(part.m,part.f,center,r,finish)
            # An overlap's light lip casts a narrow return, not a full-height
            # duplicate tube. The crest remains smooth when the lip is absent.
            z=lip+rng.uniform(.099,.202)/self.run
            gauge=rng.uniform(.15,.188)
            while z<t1-.037/self.run:
                height=rng.uniform(.011,.015)
                row=[]
                for delta,dz in ((-.006,-.003),(.001,height),(.044,-.002)):
                    t=z+delta/self.run
                    row.append([self.at(x+dx,t)+Z*(dz+elev) for dx,elev in section[1:-1]])
                part.f.patch(row,rng.choice((finish,finish,PLATES[1],PLATES[2])),soft=True)
                z+=(gauge+rng.uniform(-.022,.022))/self.run
            # Flying rafters are visible from beneath the corner. Their ends
            # are cut perpendicular to the local pitch and stained vermilion.
            tmax=min(t1,.982,2.33/self.run)
            path=[self.at(x,tmax*s)-Z*.164-n*.077*(1-s) for s in span(5)]
            bowed(part.m,path,.081,.096,FIR,-u)
            p=path[0]
            end=(p-path[1]).normalized()
            part.d.beam(p-end*.002,p+end*.044,.087,.102,CHERRY,across=u,edge=.006,caps=2)
            if i==count-1:continue
            # The shield between two round ends is gently lobed, with an
            # integral drip point. The same board works from both directions.
            xmid=x+pitch*.5
            c=self.at(xmid,0)+n*.051-Z*.023
            foot=[(-.389,.13),(-.34,-.077),(-.237,-.185),(-.103,-.237),
                  (0.,-.39),(.103,-.237),(.237,-.185),(.34,-.077),(.389,.13)]
            poly=[c+u*(a*pitch)+Z*(b*pitch)+n*(.009*abs(b)) for a,b in foot]
            part.d.carved(poly,n,.072,finish)
            if detail:
                rim=[c+u*(a*pitch*.759)+Z*(b*pitch*.762)-.006*Z+n*.089*.49 for a,b in foot[1:-1]]
                part.f.carved(rim,n,.013,TILE_FACE)

    def hip(self,part,dx,dy,height,scale=1.):
        """One blade. Its tip, bearing surface and carved shoulder are distinct."""
        upper=self.hip_end
        v=(self.edge(upper)-self.edge(0))
        axis=V((v.x,v.y,0)).normalized()
        across=Z.cross(axis)
        out=self.row.u*dx+self.row.n*dy
        # Curved tip from a splayed shoulder into a very narrow clay fin.
        # Each station specifies two rails. At the tip the cross-section tilts
        # with the curve so the blade stays thin even when viewed from below.
        dip=self.edge(upper*.013)
        heel=(self.edge(0).z-dip.z)/max(.001,(self.edge(0)-dip).length)
        slope=min(.285,max(.055,heel*out.length/(height-.164*scale)))
        stations=[]
        for s,spread in ((1.,.432),(.991,.482),(.973,.489),(.947,.436),(.87,.402),(.781,.411),
                         (.69,.433),(.635,.467),(.56,.497),(.46,.538),(.36,.61),(.281,.708),
                         (.208,.814),(.14,.906),(.071,.964),(.029,.992)):
            summit=.164*scale+(height-.164*scale)*s*(slope+(1.-slope)*s**1.12)
            center=self.edge(0)+out*s
            a=center+Z*summit
            b=center-(.03+.166*(1.-s)**1.73)*scale*Z-axis*scale*(.089*s**.64)
            # b is the outboard, lower edge of the sloping blade.
            b+=Z*summit
            stations.append((b,a,spread*scale))
        for s in span(25):
            c=self.edge(upper*s)
            stations.append((c-Z*.031*scale,c+Z*.164*scale,scale*(1.-.14*s)))
        rings=[]
        for b,a,w in stations:
            rings.append([b.lerp(a,t)+across*(x*w) for x,t in (
                (-.107,0),(.107,0),(.106,.47),(.091,.86),(.062,1.),
                (-.062,1.),(-.091,.86),(-.106,.47))])
        part.s.sweep(rings,RIDGE,soft=True)
        for k in (-1.,1.):
            rings=[]
            for b,a,w in stations[2:]:
                rings.append([b.lerp(a,t)+across*((.097*k+x)*w) for x,t in
                              ((-.016,.55),(.016,.55),(.019,.636),(-.019,.636))])
            part.d.sweep(rings,TILE_LIP,soft=True)
        # Mortar seams on the two terminal pieces. The narrow dark line
        # describes a joint, without assigning any unverified iconography.
        for j in (4,8):
            loop=[]
            for v0 in (-.065,.065):
                a,b=stations[j],stations[j+1]
                c,d=stations[j],stations[j-1]
                ends=a if v0==0 else (b if v0>0 else d)
                low=a[0].lerp(ends[0],abs(v0))
                high=a[1].lerp(ends[1],abs(v0))
                w=a[2]
                loop.append([low.lerp(high,t)+across*(x*w) for x,t in
                    ((-.116,-.04),(.116,-.04),(.117,.46),(.097,.9),(.067,1.034),
                     (-.067,1.034),(-.097,.9),(-.117,.46))])
            part.f.sweep(loop,RIDGE_SEAM,soft=True,caps=0)
        path=[self.edge(upper*t)-Z*.185 for t in span(15)]
        bowed(part.m,path,.185,.201,FIR,across,.018)
        # Carved flying hip. The upper and lower arrises taper by different
        # amounts. A short central tongue is housed in two stepped cheeks.
        tip=self.edge(0)
        timber=[]
        for a,b,c,width in ((-.69,-.382,-.213,.083),(-.474,-.329,-.151,.103),
                            (-.258,-.296,-.125,.109),(-.046,-.289,-.097,.099),
                            (.031,-.272,-.064,.093),(.077,-.234,-.043,.091),
                            (.108,-.192,-.024,.086),(.142,-.159,-.007,.075),
                            (.165,-.152,-.004,.071),(.177,-.145,-.011,.067)):
            timber.append([tip-axis*a+Z*((b+c)*.5+v)+across*x
                           for x,v in profile(width*2,c-b,.008)])
        # The cross section is oriented along the outgoing (negative) axis.
        # Reverse each ring so that the exposed end grain faces outwards.
        part.d.sweep([r[::-1] for r in timber],CINNABAR,soft=True,cap_paint=CHISEL)
        for k in (-1.,1.):
            offset=across*(k*.111)
            cheek=[(-.478,-.27),(-.402,-.172),(-.113,-.092),(.037,-.065),
                   (.072,-.103),(.04,-.179),(-.048,-.237),(-.122,-.248),
                   (-.217,-.291),(-.412,-.326)]
            pts=[tip+offset-axis*x+Z*z for x,z in cheek]
            part.d.carved(pts,across,.026,OAK)
        front=tip-axis*.177-Z*.078
        part.f.pipe(front+axis*.003,front-axis*.009,.013,CHISEL,count=10,endgrain=FIR)


def pyramidal(asset,title,base,spec,offset=0,flashing=False):
    for i,(face,u) in enumerate(FACADES):
        row=Bay(V((0,0,spec['eave']-base)),u)
        a=(spec['width'],spec['depth'])
        w,d=a[i%2],a[1-i%2]
        c,b=spec['top'][i%2],spec['top'][1-i%2]
        plane=Plane(row,w,d,c,b,spec['summit']-spec['eave'],spec['sweep'],
                    pitch_a=.487 if flashing else .403,heel=2.39 if flashing else 3.45)
        part=asset.part(title+' · '+face+'坡')
        plane.body(part)
        if flashing:plane.apron(part,.832)
        plane.tiles(asset.part(title+' · '+face+'瓦'),offset+i*113,.229,.85 if flashing else .993)
        delta=(spec['dx'],spec['dy'])
        plane.hip(asset.part(title+' · '+face+'转角'),delta[i%2],delta[1-i%2],spec['rise'])


def pinnacle(asset,title,base,peak):
    """The neck and shoulder are fitted to 1575. One swelling body only."""
    scale=(peak-base)/1.421
    c=V((0.,0.,base))
    stock=Stock()
    stock.spindle(c,[(-.087,.28),(.02,.322),(.049,.319),(.093,.258),(.139,.228)],RIDGE,count=32)
    stock.spindle(c,[(.084,.307),(.099,.316),(.132,.311),(.166,.295),
                     (.201,.249),(.215,.216),(.24,.206),(.305,.209)],FOOT,count=36)
    curve=[(.262,.204),(.284,.259),(.312,.298),(.362,.323),(.424,.343),(.511,.353),
           (.584,.349),(.648,.326),(.705,.287),(.759,.237),(.809,.185),(.853,.153),
           (.904,.129),(.973,.111),(1.044,.101),(1.125,.097),(1.197,.099),(1.26,.107),
           (1.322,.119),(1.391,.14),(1.409,.154),(1.421,.155),(1.421,.101),
           (1.398,.097),(1.315,.082),(1.225,.077),(1.17,.069)]
    stock.spindle(c,[(z*scale,r) for z,r in curve],FINIAL,count=40)
    asset.put(stock,title+' · 颈肩','s',c)
    band=asset.part(title+' · 收边')
    band.d.spindle(c,[(.251,.202),(.256,.223),(.27,.228),(.282,.217)],FOOT,count=32,caps=0)
    band.d.spindle(c,[(.289,.236),(.30,.29),(.31,.308),(.319,.305)],FOOT,count=32,caps=0)


def gable_roof(asset,title,center,size,rise,curl=.426,gable=.548):
    """Half-hipped hall, with a plastered tympanum and a short returned ridge."""
    w,d=size
    g=w-d*gable
    cut=max(.27,min(.65,gable-.15))
    c=vector(center) if not isinstance(center,V) else center
    for i,(face,u) in enumerate(FACADES):
        end=i%2==1
        row=Bay(c,u)
        plane=(Plane(row,d,w,d*(1-cut),g,rise,curl,pitch_end=cut,pitch_a=.595) if end
               else Plane(row,w,d,g,0.,rise,curl,hip_end=cut,pitch_a=.595))
        part=asset.part(title+' · '+face+'坡')
        plane.body(part)
        plane.tiles(asset.part(title+' · '+face+'瓦'),640+i*193,.242,.986,False)
        plane.hip(asset.part(title+' · '+face+'转角'),.184,.169,.391,.84)
        if not end:continue
        # Set the light gable behind the bargeboard. The gable has thickness,
        # and is visible both from outside and from within the tea room.
        base=plane.at(0,1.)-.183*row.n-.094*Z
        outline=[base-u*(d*(1-cut)),base+u*(d*(1-cut))]
        for s in reversed(span(16)):
            x=(2*s-1)*d*(1-cut)
            t=1.-abs(x)/d
            z=c.z+rise*t*(.595+.405*t)
            outline.append(base+u*x+Z*(z-base.z))
        part.s.carved(outline,row.n,.133,LIMEWASH)
        part.m.beam(base-u*(d*(1-cut)),base+u*(d*(1-cut)),.252,.145,FIR,edge=.008)
        for k in (-1.,1.):
            path=[c+row.n*g+u*(d*(1-t)*k)+Z*(rise*t*(.595+.405*t)) for s in span(12)
                  for t in (cut+s*(1-cut),)]
            bowed(part.m,[p-.06*Z for p in path],.224,.173,OAK,row.n*k,.017)
            bowed(part.m,[p+.066*Z for p in path],.147,.153,RIDGE,row.n*k,.024)
            bowed(part.d,[p+.141*Z for p in path],.171,.036,TILE_LIP,row.n*k,.009)
    part=asset.part(title+' · 正脊')
    crest=[c+X*(s*g)+Z*(rise+.076*lift(s)) for t in span(24) for s in (2*t-1,)]
    bowed(part.s,[p+Z*.081 for p in crest],.236,.232,RIDGE,Y,.014)
    bowed(part.m,[p+Z*.197 for p in crest],.287,.069,TILE_LIP,Y,.011)
    for i,k in ((0,-1),(-1,1)):
        tip=crest[i]
        part.m.block(tip+Z*.162,(.177,.302,.387),RIDGE,edge=.018)
        for j in (-1,1):
            part.d.beam(tip+Z*.268,tip-X*(k*.194)+Y*(j*.067)+Z*.389,.083,.109,RIDGE,edge=.013)

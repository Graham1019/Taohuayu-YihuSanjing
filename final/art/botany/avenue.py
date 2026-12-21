"""Trained willows and peaches. The C++ branch attachments are the armature.

We keep those observed control points for every LOD and bend the whole tree
together in Avenue.inl, including the runtime billows and young shoots.
"""
from pathlib import Path
from math import pi, tau, sin, cos, exp, sqrt
from random import Random
import re
from atelier import Sheet,V,Z,Y,orient,unit,smooth,ip

KEYS=['spire','crook','fork','arch','shawl','snow','blush','green']
LABELS=dict(zip(KEYS,('直柳','回身柳','并干柳','斜拱柳','悬枝柳','白桃','绯桃','青桃')))
EVIDENCE='O01, T05. Existing survey roots and junctions. K1A1503 informs spacing only. Bark and pruning wounds are interpretations.'

class Seed:
    """Same stream as Flora.cpp, independent of LOD."""
    def __init__(self,s):
        self.s=s or 1
    def next(self):
        x=self.s
        x^=(x<<13)&0xffffffff
        x^=x>>17
        x^=(x<<5)&0xffffffff
        self.s=x
        return x
    def __call__(self,a,b):
        return a+(b-a)*((self.next()>>8)/16777216.)

def half(path):
    out=[]
    for i,(a,b) in enumerate(zip(path,path[1:])):
        u,w=path[max(0,i-1)],path[min(len(path)-1,i+2)]
        out.extend([a,(a+b)*.5625-(u+w)*.0625])
    return out+[path[-1]]

def guides():
    src=Path(__file__).resolve().parents[2]/'westlake/flora/Avenue.inl'
    text=src.read_text().split('constexpr Tree forms[Count]={')[1].split('};')[0]
    chunks=re.findall(r'-?\d*\.?\d+',re.sub(r'//.*','',text))
    assert len(chunks)==len(KEYS)*58
    cursor=iter(chunks)
    def control():
        x,y,z=[float(next(cursor)) for i in range(3)]
        return V((x,-z,y))
    table={}
    for key in KEYS:
        seed,base=int(next(cursor)),float(next(cursor))
        main=[control() for _ in range(7)]
        stream=Seed(seed)
        arms=[]
        for i in range(5):
            knot,m,b=int(next(cursor)),control(),control()
            if (key=='spire' and i==1) or (key=='crook' and i==2):
                continue
            a=main[knot]
            rng=Seed(stream.next())
            side=unit((b-a).cross(Z))
            h=a.lerp(m,.465)+side*rng(-.179,.148)+Z*rng(-.081,.095)
            j=m.lerp(b,.532)+side*rng(-.24,.21)+Z*rng(-.069,.115)
            line=[a,h,m,j,b]
            curl=half(line)
            off=Seed(rng.s^0x21af33)
            for ix in range(1,9,2):
                curl[ix]+=side*off(-.071,.065)+Z*off(-.059,.061)
            arms.append((knot,[half(curl),curl,line,[a,m,b]]))
        table[key]=seed,base,main,arms
    return table

GUIDES=guides()
# Post-pruning callus. Each entry is a fractional height along the leader,
# azimuth, radius relative to basal girth, residual length in metres.
PRUNE={
 'spire':[(.49,2.24,.311,.152),(1.78,4.29,.225,.086)],
 'crook':[(.41,.01,.264,.081),(1.94,1.41,.413,.129)],
 'fork':[(.73,3.91,.412,.177),(2.14,.17,.414,.081),(3.19,5.21,.24,.129)],
 'arch':[(.33,5.38,.461,.172),(1.24,.64,.471,.118),(3.22,1.32,.287,.163)],
 'shawl':[(.57,2.46,.517,.197),(1.87,3.68,.376,.137)],
 'snow':[(.32,3.73,.38,.113),(1.72,1.27,.341,.141)],
 'blush':[(.66,5.18,.41,.141),(2.14,.52,.261,.119)],
 'green':[(.42,1.75,.273,.135),(1.58,4.12,.437,.127),(3.07,.75,.311,.087)]}

class Avenue:
    def __init__(self,key,lod):
        self.key,self.lod=key,lod
        self.seed,self.base,self.main,self.arms=GUIDES[key]
        self.lane=KEYS.index(key)<3
        self.peach=KEYS.index(key)>4
        self.bark=V(((.234,.227,.226),(.197,.181,.164),(.212,.201,.193),(.227,.219,.185),
                     (.202,.193,.174),(.249,.211,.193),(.258,.217,.206),(.231,.193,.172))[KEYS.index(key)])
        root=Random(self.seed^0x96abc3e)
        count=root.randrange(5,8)
        phase=root.uniform(-pi,pi)
        self.roots=[(tau*(i+root.uniform(-.26,.26))/count+phase,root.uniform(.72,1.24),
                    root.uniform(-.53,.53),root.uniform(.68,1.24)) for i in range(count)]
        self.phase=phase
    def girth(self,t):
        # The taper slows down just below a fork and tightens above it.
        sections=[1.,.951,.753,.611,.474,.302,.091] if not self.peach else [1.,.937,.791,.665,.531,.348,.105]
        off=sum(.097*exp(-((t-k+.025)/.178)**2) for k,_ in self.arms)
        return self.base*(ip(sections,t/6)+off)
    def cut(self,s,t,a,q,l):
        r=self.girth(t)
        p=ip(self.main,t/6)
        axis=unit(orient(a)+Z*(.51+.28*sin(1.91*t)))
        u=unit(axis.cross(Z))
        v=axis.cross(u)
        radius=q*self.base
        if self.lod==0:
            rings=[(.31*r,1.34,1.),(.69*r,1.61,.843),(r+.25*l,1.2,.919),
                   (r+.67*l,1.,1.),(r+.97*l,.946,1.126),(r+l,.799,1.15),
                   (r+.94*l,.713,.734),(r+.941*l,.59,1.492),(r+.976*l,.17,1.312)]
        else:
            rings=[(.47*r,1.27,1.),(.87*r,1.51,.923),(r+l,.88,1.123),(r+.984*l,.64,1.395)]
        sides=15 if self.lod==0 else 7
        last=None
        for i,(x,width,exposure) in enumerate(rings):
            row=[]
            center=p+axis*x
            for j in range(sides+1):
                b=tau*(j%sides)/sides
                wav=.099*cos(3*b+t)+.071*sin(6*b-t)
                out=radius*(1+wav)*width
                point=center+u*(out*cos(b))+v*(out*sin(b)*1.093)+axis*(radius*.48*wav)
                color=self.bark*(exposure+.402*wav)
                if i>=len(rings)-2:color=color.lerp(V((.356,.252,.175)),.397)
                row.append(s.v(point,color,(.15*t+i*.023,j*tau*radius/sides),radius))
                if j and last:
                    s.face(last[j-1],last[j],row[j],row[j-1])
            last=row
        scar=V((.305,.206,.149))
        for j in range(sides):
            ids=[]
            for k in [j,j+1]:
                b=tau*k/sides
                ids.append(s.v(s.p[last[k]],scar,(.113+.053*cos(b),.073+.053*sin(b)),radius,axis))
            ids.append(s.v(center-axis*(.084*radius),scar*.703,(.113,.073),radius,axis))
            s.face(*ids)
    def leader(self,s):
        # Keep close rings at the chalk boundary without an artificial split.
        p=self.main
        r=self.base
        lod=self.lod
        if lod>=3:
            trail=[-p[0]*.189]+p[:1]+p[2::2]
            width=[1.488*r,r,self.girth(2),self.girth(4),.021]
            if self.lane and lod==3:
                trail.insert(2,p[0].lerp(p[1],.09))
                width.insert(2,.99*r)
            s.strand(trail,width,2,self.bark)
            return
        ys=[[-.223,-.042,.064,.127,.215,.326,.457,.682,.863,.924,.965,1.,1.032,1.074],
            [-.223,.069,.173,.357,.759,.94,1.,1.073],
            [-.223,.153,.414,.937,1.051]][lod]
        if not self.lane:
            ys=[[ -.223,-.042,.064,.127,.215,.326,.457,.682,.842,1.],
                [-.223,.072,.211,.579,1.],[-.223,.159,.475,1.]][lod]
        path=[q*p[0] for q in ys if q<1.]
        times=[q-1. for q in ys if q<1.]
        leader=half(half(p)) if lod==0 else half(p) if lod==1 else p
        num=6/(len(leader)-1)
        if self.lane:
            for q in ys:
                if q>=1:
                    path.append(p[0].lerp(p[1],q-1))
                    times.append(q-1)
        else:
            path.append(p[0]);times.append(0.)
        path+=leader[1:]
        times+=[k*num for k in range(1,len(leader))]
        dims=(29,13,7)[lod]
        old=None
        arc=0.
        for j,(p0,t) in enumerate(zip(path,times)):
            prev=path[max(0,j-1)]
            axis=unit(path[min(j+1,len(path)-1)]-prev)
            arc+=(p0-prev).length
            x=unit(axis.cross(Y)) if old is None else unit(x-axis*x.dot(axis))
            y=axis.cross(x)
            row=[]
            for m in range(dims+1):
                a=tau*(m%dims)/dims
                v=x*cos(a)+y*sin(a)
                # Irregular growth ribs run from the upper stem into the
                # actual directions of the larger lateral roots below grade.
                foot=exp(-max(0,p0.z)*5.22)
                root=sum(amp*max(0,v.dot(orient(angle+.213*sin(p0.z*3.73+angle))))**22
                         for angle,amp,_,_ in self.roots)
                w=self.phase+.513*sin(arc*1.04)+.43*arc
                corr=.049*sin(3*a+w)+.029*cos(5*a-1.031*w)+.036*sin(7*a+.53*w)
                corr+=.017*sin(11*a-1.23*w)+.009*cos(17*a+2*w)
                bulge=.019*cos(5.4*t+a)
                radius=self.girth(t)*(1+corr+bulge+(.234+.57*root)*foot)
                color=self.bark*(1.+1.914*corr-.162*root*foot+.044*sin(17.*a+3.4*arc))
                row.append(s.v(p0+v*radius,color,(arc+.263*self.phase,tau*m*r/dims),r))
                if m and old:
                    s.face(old[m-1],old[m],row[m],row[m-1])
            old=row
    def roots_at(self,s):
        lod=self.lod;r=self.base
        for ang,weight,hook,length in self.roots:
            out=orient(ang)
            side=Z.cross(out)
            reach=(.341 if self.lane else .459)*length
            line=[self.main[0]*.419+out*(.42*r),
                  self.main[0]*.197+out*(r*.891)+side*(hook*.039),
                  out*(r*1.16)+side*(hook*.107)+Z*(.136*weight),
                  out*(.763*reach)+side*(hook*.128)+Z*(.059*weight),
                  out*reach+side*(hook*.042)-Z*.069]
            radii=[q*r*weight for q in (.39,.386,.337,.263,.134)]
            if lod>0:
                line=line[::2];radii=radii[::2]
            s.strand(line,radii,[9,5][lod],self.bark*.912,grain=.56,tip=False)
            if lod==0 and abs(hook)>.214:
                tip=line[2]+out*(reach*.198)+side*(.323*hook)-Z*.201
                mid=line[2].lerp(tip,.692)+Z*.025
                s.strand([line[2],mid,tip],[.181*r,.114*r,.014*r],6,self.bark*.79,grain=.61)
    def frame(self,s):
        lod=self.lod
        for knot,guides in self.arms:
            track=guides[lod]
            width=self.base*((.527 if self.lane else .479)-.052*knot)
            sizes=[]
            for j,q in enumerate(track):
                t=j/(len(track)-1)
                tip=(.01,.012,.014,.018)[lod]
                swelling=(1.158 if knot<3 else 1.037)+.391*exp(-((t-.054)/.108)**2)
                sizes.append(tip+(width-tip)*(1.-t)**.78*swelling)
            s.strand(track,sizes,(9,5,3,2)[lod],self.bark,grain=.894 if lod<2 else 0.)
            if lod==0:
                # Raised bark lip wrapping into the loaded crotch.
                a,b,c=track[:3]
                side=unit((c-a).cross(Z))
                for sign in (-1,1):
                    rail=[a-Z*(.293*width),a.lerp(b,.511),b,b.lerp(c,.572)]
                    offset=[.796,1.021,.901,.579]
                    rim=[pt+side*(sign*width*q) for pt,q in zip(rail,offset)]
                    s.strand(rim,[width*k for k in (.212,.29,.24,.049)],5,self.bark*.899,grain=.38)
    def build(self,root,materials):
        key=('willow-' if self.key in ('spire','crook') else '')+f'{self.key}-{self.lod}'
        s=Sheet(32)
        self.leader(s)
        ob=s.finish('主轴 · 周向皮纹',root,key,materials)
        ob['registration']='Avenue.inl / '+self.key+' · local position before the shared clearance bend'
        ob['girth_radius']=self.base
        ob['leader_m']=[tuple(v) for v in self.main]
        if self.lod<2:
            s=Sheet(32);self.roots_at(s);s.finish('根颈 · 表土下收尾',root,key,materials)
            s=Sheet(32)
            for args in PRUNE[self.key]:self.cut(s,*args)
            s.finish('旧锯口 · 伤流与封边',root,key,materials)
        if self.lod<4:
            s=Sheet(32);self.frame(s);s.finish('承重侧枝 · 悬枝接点',root,key,materials)

def create(name,lod,root,materials):
    Avenue(name,lod).build(root,materials)

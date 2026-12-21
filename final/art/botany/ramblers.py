"""Huagang shrub studies from the architecture of the *plant* in T06.

A local +X cane is trained toward the water. Camera coordinates do not enter
the model. A single planting point is the centre of the porcelain foot, Z=0.
The canopy can be inspected with the pot hidden in all five mesh resolutions.
"""
from random import Random
from math import pi,tau,sin,cos
from atelier import Sheet, V, X, Y, Z, orient, unit, gold, smooth, ip, resample

LABELS={'garland':'花瀑 · 临池东枝','carmin':'绯红 · 斜引','tea':'茶红 · 尚含苞','ivory':'浅绯 · 摇曳'}
KEYS=tuple(LABELS)
EVIDENCE='T06 in summer. Stems above soil at 0.267 m. Species, pruning, blossom age and unseen wall side remain estimates.'

# Shoulder, terminal, number of sprays. Dominant sweeps are shaped by hand,
# including the pendant cane over the coping, as seen from the fish pool.
FAN=[
    ((.299,-.057,.614),(.933,-.054,-.294),7),
    ((.337,.174,.647),(.815,.236,-.119),5),
    ((.336,-.196,.614),(.684,-.431,.172),5),
    ((.296,-.117,.631),(.433,-.553,.693),4),
    ((.345,.058,.798),(.593,-.088,.732),5),
    ((-.064,.195,.631),(-.246,.44,.649),3),
    ((-.115,-.167,.626),(-.227,-.406,.394),2),
    ((.057,.325,.63),(.286,.568,.378),4),
    ((-.016,.173,.962),(.116,.238,1.225),3),
    ((.114,-.165,.881),(.224,-.319,1.049),4),
    ((.077,-.013,1.011),(-.072,-.168,1.367),3),
    ((-.132,.019,.955),(-.238,.146,1.032),3),
    ((.242,.319,.817),(.353,.536,.751),3),
    ((.321,.059,.719),(.64,.098,.241),4),
    ((-.111,.23,.58),(-.122,.471,.302),1),
    ((.151,-.073,.568),(.057,-.469,.4),2),
    # Only the old corner pot can drape over both coping lines.
    ((.313,-.16,.596),(.628,-.263,-.128),7),
    ((.273,.241,.578),(.722,.425,-.174),6),
    ((-.084,.255,.573),(-.131,.515,.045),6),
    ((-.097,.22,.512),(-.092,.543,.228),4),
    ((.237,.33,.617),(.346,.467,.119),5)
]

def point(x):
    """Local E, S, up for consistency with the site drawing."""
    return V((x[0],-x[1],x[2]))

def path_tangent(points,t):
    return unit(ip(points,min(t+.053,1))-ip(points,max(0,t-.053)))

def ribbon(mesh,rows):
    for a,b in zip(rows,rows[1:]):
        for j in range(1,len(a)):
            mesh.face(a[j-1],a[j],b[j],b[j-1])

class Stock:
    def __init__(self,key,lod):
        self.variant=KEYS.index(key)
        self.seed=(2851297,126177,170141,558127)[self.variant]
        self.lod=lod
        self.leaf=Sheet(43,39)
        self.wood=Sheet(32)
        self.bloom=Sheet(54)
        self.modes=[0]*4
        self.centers=[]
        self.tone=V((.243,.296,.132))
        self.opening=[]

    def feather(self,p,axis,span,brightness,rng):
        # Odd-pinnate leaflet spray. Rolled margins alternate around a sunken rib.
        lod=self.lod
        side=unit(axis.cross(Z),X)
        n=unit(side.cross(axis)+side*rng.uniform(-.76,.8)+.463*Z)
        path=[p,p+span*(.34*axis+.037*n),p+span*(.63*axis+.023*n)]
        if lod<3:
            self.wood.strand(path,[.00173,.00123,.00072],3 if lod==0 else 1,self.tone)
        tint=V((.619,.951,.984))*brightness
        wings=2 if lod==0 else 1 if lod<3 else 0
        for k in range(2*wings+1):
            if k==0:
                start=path[-1] if lod<3 else p
                d=axis
                l=span*(.531,.594,.707,1.14,1.22)[lod]
            else:
                sign=-1 if k%2 else 1
                start=ip(path,.713-(k>2)*.39)
                d=unit(axis*(.717 if k<3 else .568)+sign*side+.116*n)
                l=span*(.41 if k<3 else .302)*(1.+lod*.155)
            w=l*(.265,.263,.343,.455,.49)[lod]
            b=unit(d.cross(n),side)
            h=unit(b.cross(d))
            color=tint*(.98+.095*sin(2.4*k+span*31))
            part=rng.random()
            # The true leaflet tip flexes. Its unscaled attachment never lifts.
            start_id=self.leaf.v(start,color*.62,(0.,.5),part)
            old=[]
            count=(5,3,1,1,1)[lod]
            for j in range(1,count+1):
                f=j/(count+1)
                radius=(sin(f*pi)**.83)*w*(1.22-.46*f)
                m=start+l*(d*f+h*(.111*sin(pi*f)-.093*f*f))
                groove=.21*radius
                edges=[(m+b*radius,color), (m-b*radius,color*.79)]
                if lod<3:edges.insert(1,(m-h*groove,color*1.07))
                row=[self.leaf.v(q,c*(.87+.144*f),(f,u/(len(edges)-1)),part)
                     for u,(q,c) in enumerate(edges)]
                if j==1:
                    for a,bt in zip(row,row[1:]):self.leaf.face(start_id,a,bt)
                else:ribbon(self.leaf,[old,row])
                old=row
            tip=self.leaf.v(start+l*(d-.121*h),color*.934,(1,.5),part)
            for a,bt in zip(old,old[1:]):self.leaf.face(a,tip,bt)

    def flower(self,p,axis,scale,rng,group):
        lod=self.lod
        stage=rng.random()+(.135,.092,-.206,.039)[self.variant]
        mode=0 if stage<.153 else 1 if stage<.43 else 2 if stage<.94 else 3
        # Young shoots carry more buds than the heavy hanging sprays.
        if group>=8 and mode==3:mode=0
        if group<=2 and mode==3 and self.variant<2:mode=2
        tint=rng.random()
        pale=(.188,.097,.282,.454)[self.variant]+.484*tint
        core=V((.668,.047,.099)).lerp(V((.991,.304,.227)),pale*.67)
        rim=V((.992,.074,.239)).lerp(V((1.,.678,.751)),pale)
        if mode==3:
            rim=V((.981,.624,.416)).lerp(rim,.49)
            core=V((.682,.274,.138))
        scale*=(1.154,1.081,.946,.913)[self.variant]
        dims=scale*(.024,.036,.048,.043)[mode]
        # A local branch may cross another but avoid flowers sharing their centres.
        if any((q-p).length<(r+dims)*.798 for q,r in self.centers):
            return
        self.centers.append((p,dims))
        self.modes[mode]+=1
        part=rng.random()
        a=unit(axis.cross(Z),X)
        b=unit(axis.cross(a))
        if lod==0:
            for j in range(5):
                t=j*gold
                d=a*cos(t)+b*sin(t)
                e=axis.cross(d)
                h=p-.009*axis
                nodes=(h+.004*e,h-.004*e,p+.014*d+.007*axis,p+.02*d+axis*(.026 if mode==0 else -.001))
                indices=[self.wood.v(x,self.tone*.89,uv) for x,uv in zip(nodes,[(0,0),(1,0),(.5,.7),(.5,1)])]
                self.wood.face(indices[0],indices[1],indices[2])
                self.wood.face(indices[0],indices[2],indices[3])
        if lod>=3:
            sides=6 if lod==3 else 4
            inner=[]
            for j in range(sides):
                ang=part*tau+j*tau/sides
                d=a*cos(ang)+b*sin(ang)
                inner.append(self.bloom.v(p+d*dims*(1+.079*sin(ang*3))+
                                         axis*(.015+.013*(mode<2)+.004*cos(ang*2)),
                                         rim,(.5+.499*cos(ang),.5+.499*sin(ang)),part))
            pivot=self.bloom.v(p-.004*axis,core,(.5,.5),part)
            peak=self.bloom.v(p+axis*(.028+.012*(mode<2)),core*.921,(.5,.5),part)
            for j in range(sides):
                self.bloom.face(pivot,inner[j],inner[j-1])
                self.bloom.face(peak,inner[j-1],inner[j])
            return
        # Threaded spiral of cupped petals. Outer edges bleach toward the light,
        # inner ones are shorter and close over the heart. The lip curls on spent petals.
        count=((7,14,21,11),(5,8,11,7),(4,5,6,5))[lod][mode]
        low_ring=mode==3
        phase=rng.uniform(0,tau)
        for k in range(count):
            u=(k+.27)/count
            outer=1.-u
            tilt=phase+gold*k+rng.uniform(-.131,.127)
            d=cos(tilt)*a+sin(tilt)*b
            e=axis.cross(d)
            l=scale*rng.uniform(.932,1.063)
            radius=l*(.0051+outer*(.014,.029,.047,.05)[mode])
            reach=l*(.037,.041,.038,.031)[mode]*(1.-(.13,.381,.764,1.21)[mode]*outer**1.8)
            width=l*(.006+(.009,.013,.021,.019)[mode]*outer)
            curl=l*(.0024+.007*outer)
            seg=(4,2,2)[lod];across=(5 if k<6 else 4,3 if k<4 else 2,1)[lod]
            edge=rim*(.874+.127*outer)
            blush=core.lerp(rim,.307*u)
            rows=[]
            for j in range(seg+1):
                f=j/seg
                row=[]
                for r in range(across+1):
                    side=2*r/across-1
                    projection=(.069+.931*f)*radius
                    wave=.0019*sin(side*4+tilt*3)*f*f
                    flare=(.041+.972*sin(.577*pi*f)**.89)
                    # Petals fan out, round over both shoulders and cup gently
                    # around the central outer edge. The central notch stays shallow.
                    petal=.811*abs(side)**3+.14*max(0.,1.-abs(side)*4.)
                    t=f*(1.-.126*petal*f*f)
                    out=projection-.123*radius*f**3*petal+(curl+.0027*u)*sin(pi*t)*(.427+.39*u)-.179*curl*f*side**2
                    if mode==0:out-=.49*radius*f**4
                    rise=t*reach+l*wave+.691*curl*t*(1.-t)-.48*curl*abs(side)**2*t
                    if low_ring:rise-=.35*outer*curl*f**5
                    q=p+d*out+e*(side*width*flare+.095*width*sin(tilt+4.5*f))+axis*rise
                    color=blush.lerp(edge,f**1.25)*(.742+.267*f)
                    idx=self.bloom.v(q,color,(r/across,f),part)
                    if lod==0:self.opening.append((idx,f**2*outer*d*.0048-axis*(f**4*outer*.0078)))
                    row.append(idx)
                rows.append(row)
            ribbon(self.bloom,rows)
        if lod==0 and mode>=2:
            for j in range(9):
                t=j*gold
                d=cos(t)*a+sin(t)*b
                start=p+axis*.017
                tip=p+d*.008+axis*(.033+.003*sin(3*t))
                self.bloom.strand([start,tip],[.00092,.00132],3,(.996,.617,.098),part=part)

    def canes(self):
        lod=self.lod
        for i,(elbow,end,count) in enumerate(FAN):
            if self.variant!=0 and i>=16:continue
            if self.variant==2 and i in (0,1,3,8,10,12,14):continue
            if self.variant==3 and i in (0,2,4,5,8,13):continue
            if self.variant==1 and i in (7,11,13):continue
            rng=Random(self.seed+17957*i)
            a=point(elbow); b=point(end)
            if self.variant==1:
                b.y*=-.827;a.y*=-.85
                if i==0:b.z=.064
                if i==1:b.z=.113
                if i>6:b.x+=.128
            if self.variant in (2,3):
                b.xy*=.79
                b.z=max(.294,.247+.839*(b.z-.247))
                a.z=.252+.794*(a.z-.251)
                if self.variant==3:
                    b.y=-b.y;a.y=-a.y
                    if i==10:b.x+=.201
            aim=unit(V((a.x,a.y,0.)))
            side=aim.cross(Z)
            root=aim*rng.uniform(.017,.053)+Z*.249
            fork=root+aim*.028+Z*.139+side*rng.uniform(-.014,.019)
            tip=b
            half=a.lerp(b,.52)
            half.z+=.051 if i>2 else .093
            half+=side*rng.uniform(-.051,.053)
            if b.z<.258:
                half+=aim*.071
                half.z+=.094
            body=[root,fork,a,half,tip]
            path=resample(body,3)
            sides=(6,4,2,1,1)[lod]
            base=rng.uniform(.0061,.0092)
            radii=[base*(1.-.653*t/(len(path)-1)) for t in range(len(path))]
            self.wood.strand(path,radii,sides,V((.278,.295,.121)),grain=0)
            if lod==0:
                # Short hooked prickles on the mature canes, below the soft tip.
                for j in range(3):
                    t=.19+.123*j
                    q=ip(path,t)
                    self.wood.strand([q,q+side*((-1)**j)*.017-Z*.006],[.0031,.0006],3,(.419,.249,.147))
            # Foliage and flower random streams are disjoint, enabling the
            # medium-level topology to simplify without re-siting blooms.
            shoots=Random(self.seed+17*i)
            for j in range(11):
                t=.194+.075*j
                q=ip(path,t)
                dir=unit(orient(j*gold+i*1.694+shoots.uniform(-.4,.4))+Z*shoots.uniform(-.38,1.09))
                length=shoots.uniform(.117,.237)
                if q.z<.491 and q.xy.length<.48:dir=unit(dir+Z*max(0.,.61-dir.z))
                if j%(1,1,2,3,4)[lod]==0:
                    self.feather(q,dir,length*(1.,1.07,1.25,1.5,1.64)[lod],shoots.uniform(.647,.994),
                                 Random(self.seed+179*i+998*j))
                else:shoots.random()
            for j in range(count):
                r=Random(self.seed+i*5513+j*27121)
                u=1. if j==0 else 1.-(.59 if i<3 else .473)*(j+r.uniform(-.28,.112))/count
                anchor=ip(path,u)
                direct=path_tangent(path,u)
                axis=unit(direct*(.663 if not j else .213)+orient(gold*j+.817*i)*.878+
                          Z*r.uniform(.191,1.24)+X*.513)
                extent=r.uniform(.037,.09) if i>=16 else r.uniform(.043,.117)
                if self.variant==0:
                    axis=unit(axis+Y*(-.621 if i<5 or i>=16 else -.271))
                if i<=2 and anchor.z<.286:
                    axis=unit(axis+X*.267)
                p=anchor+axis*extent
                if p.z<.452 and p.xy.length<.437:
                    axis=unit(axis+Z*max(0.,.679-axis.z))
                    p=anchor+axis*extent
                stem=[anchor,anchor+axis*(.61*extent)-Z*.009,p]
                self.wood.strand(stem,[.0031,.0027,.002],(4,3,1,1,1)[lod],self.tone)
                if lod<3:
                    self.feather(stem[1],unit(orient(.852*i+3.16*j)+Z*(.683 if p.z<.512 else -.078)),.084,.932,
                                 Random(self.seed+11*i+j*87))
                self.flower(p,axis,r.uniform(.783,1.128),r,i)

def create(name,lod,root,materials):
    stock=Stock(name,lod)
    stock.canes()
    key=f'{name}-{lod}'
    title=LABELS[name]
    for sheet,sub in [(stock.wood,'茎与萼'),(stock.leaf,'复叶'),(stock.bloom,'花瓣')]:
        obj=sheet.finish(title+' · '+sub,root,key,materials)
        obj['soil_m']=.267
        if sheet is stock.bloom and lod==0:
            obj['blossoms']=len(stock.centers)
            obj['age']='苞、半开、盛开、将谢'
            obj.shape_key_add(name='花期')
            drop=obj.shape_key_add(name='外瓣垂度')
            for idx,offset in stock.opening:
                drop.data[idx].co+=offset
            drop.value=.21
    print('STAGES',name,lod,stock.modes,len(stock.centers))

"""Tree maquettes at the surveyed waterline. All distances are metres.

One skeleton per habit keeps branch attachments stable across LOD. The local
+X side reaches over water. Foliage points and their template surfaces are
editable separately in Geometry Nodes. No view or camera enters construction.
"""
from math import sin, cos, pi, tau, sqrt, exp, atan2
from random import Random
from atelier import V,X,Y,Z,Sheet,gold,unit,orient,smooth,ip
from sprays import Nursery,Sprays

LABELS={'spire':'落叶杉 · 直干铜梢','laurel':'樟木 · 托檐','salix':'垂柳 · 南汀',
        'honey':'金叶 · 隙光','shelter':'樟木 · 贴水长枝','bronze':'落叶杉 · 偏锋',
        'twin-spire':'落叶杉 · 双梢'}
KEYS=tuple(LABELS)
SURFACES={'spire':38,'bronze':38,'twin-spire':38,'laurel':33,'salix':36,'honey':34,'shelter':33}
WOOD={'spire':(.361,.276,.219),'bronze':(.332,.268,.216),'twin-spire':(.332,.268,.216),
      'laurel':(.329,.291,.241),'salix':(.374,.319,.203),
      'honey':(.378,.342,.297),'shelter':(.273,.248,.211)}
nursery=None

def setup(templates,materials):
    global nursery
    nursery=Nursery(templates,materials)

def xyz(x,depth,height):
    return V((x,-depth,height))

def fork_leader(socket):
    """Registered crook shared by the grove and the local drawing of the upper whorls."""
    shaft=[socket,xyz(-.284,.451,6.57),xyz(-.401,.788,7.28),
           xyz(-.574,1.158,8.83),xyz(-.642,1.477,10.61),
           xyz(-.563,1.518,12.38),xyz(.103,1.458,13.352),
           xyz(.277,1.315,15.04),xyz(.429,1.114,16.21),xyz(.392,1.117,17.42)]
    return shaft,[.103,.095,.089,.075,.068,.052,.048,.039,.022,.0044]

class Tree:
    def __init__(self,name,lod):
        self.name,self.lod=name,lod
        self.family=SURFACES[name]
        self.bark=V(WOOD[name])
        self.bole=Sheet(32)
        self.wood=Sheet(32)
        self.leaves=Sheet(43,self.family)
        self.tips=Sprays(nursery)

    def trunk(self,line,thick,seed):
        # Irregular ridges are geometry on the first two levels. The
        # transport frame tracks the displacement of a leaning trunk.
        rng=Random(seed)
        self.shaft=[xyz(x,d,z) for x,d,z in line]
        sides=(36,21,13,8,5)[self.lod]
        def grain(t,p):
            light=.731+.276*smooth(-.141,1.44,p.z)+.027*sin(3.32*p.z+.33)
            return self.bark*light
        # The boot is a single fluted skin. Extra rings are concentrated
        # where the toes flatten into bank mud and the ridges rise into bark.
        # Leave enough submerged skirt for a tilted or eroded shoreline.
        line=self.shaft[:1];size=thick[:1]
        for j,(a,b) in enumerate(zip(self.shaft,self.shaft[1:])):
            count=(4,3,2,1,1)[self.lod] if j<=1 else (3,2,1,1,1)[self.lod] if j==2 else 1
            for k in range(1,count+1):
                line.append(a.lerp(b,k/count))
                size.append(thick[j]+(thick[j+1]-thick[j])*k/count)
        self.bole.strand(line,size,sides,grain,grain=(.69,.57,.47,.21,.0)[self.lod],
                         steps=(2,2,1,1,1)[self.lod],tip=True)
        girth=thick[2]
        # Sculpt independent roots in the continuous surface. A sliding
        # height mask lifts the bark between roots and widens the low toe.
        n=6 if self.family!=36 else 5
        roots=[]
        for j in range(n):
            roots.append((tau*j/n+rng.uniform(-.186,.177),rng.uniform(.419,1.071),
                          rng.uniform(.861,1.473),rng.uniform(.156,.277),rng.uniform(-.27,.21)))
        for i,vertex in enumerate(self.bole.p):
            p=V(vertex);z=p.z
            if z>1.86:
                continue
            pivot=self.at(z)
            u=p-pivot
            a=atan2(u.y,u.x)
            relief=0.
            for azimuth,span,height,width,rotation in roots:
                turn=a-azimuth-rotation*z
                signed=(turn+pi)%tau-pi
                reach=max(0.,1.-max(0.,z+.183)/(girth*height*2.9))
                relief+=span*reach**1.57*exp(-.5*(signed/(width+.126*reach))**2)
            gouge=.036*sin(12.*a+sin(z*4.17))+.017*cos(17.*a-.618*z)
            toe=min(.347,1.248*girth)*relief
            claw=unit(u,X)*(toe+girth*gouge*exp(-1.818*max(.0,z)))
            self.bole.p[i]=tuple(p+claw)
            color=V(self.bole.colors[i][:3])
            color*=.974+.76*gouge+.161*relief
            self.bole.colors[i]=tuple(color)+(1.,)
        if self.lod<2:
            self.knots(seed+331,girth)

    def at(self,h):
        for a,b in zip(self.shaft,self.shaft[1:]):
            if b.z>=h:
                return a.lerp(b,(h-a.z)/(b.z-a.z))
        return self.shaft[-1].copy()

    def knots(self,seed,girth):
        rng=Random(seed)
        for i in range(4 if self.family!=38 else 7):
            t=rng.uniform(1.27,min(7.08,self.shaft[-1].z*.931))
            q=self.at(t)
            direction=orient(i*gold+rng.uniform(-.39,.57))
            length=girth*rng.uniform(.88,1.55)
            if self.family==38:
                length*=.82
            axis=unit(direction+Z*rng.uniform(.18,.72))
            radius=girth*rng.uniform(.114,.286)
            self.bole.strand([q+axis*length*.41,q+axis*length*.871,q+axis*length],
                             [radius*1.567,radius*1.126,radius],10 if not self.lod else 6,
                             self.bark*.826,tip=True,grain=.48,scar=.583)

    def member(self,line,radius,end,order=1):
        """Sweep limbs and fine twigs without simplifying their fork locations."""
        lod=self.lod
        if order==1:
            sides=(9,6,4,2,1)[lod]
        elif order==2:
            sides=(5,3,1,1,1)[lod]
        else:
            sides=(3,1,1,1,1)[lod]
        n=len(line)-1
        profile=[end+(radius-end)*(1.-j/n)**.852 for j in range(n+1)]
        self.wood.strand(line,profile,sides,self.bark*(.941 if order==1 else .841),
                         steps=2 if order==1 and lod==0 else 1,
                         grain=.68 if order==1 and sides>=6 else 0.)

    def pencil(self,a,b,r):
        if (b-a).length<.004:
            return
        if self.lod<3:
            self.wood.strand([a,b],[r,.271*r],1,self.bark*.871)
        else:
            # At long range one tapered triangle per woody tip.
            axis=b-a
            side=unit(axis.cross(Y if abs(axis.z)>.761 else Z),X)*r
            n=side.cross(axis)
            tone=self.bark*.837
            k=self.wood.v(a-side,tone,(0,0),r,n)
            self.wood.v(a+side,tone,(0,2*r),r,n)
            self.wood.v(b,tone,(axis.length,r),r,n)
            self.wood.face(k,k+1,k+2)

    def simple_leaves(self,start,axis,width,leafColor,seed):
        # Thin, individually cambered blades at eye level. The centerline
        # twist remains visible when a traveller looks along the twig.
        rng=Random(seed)
        d=unit(axis)
        h=unit(d.cross(Z),X)
        for j in range(5):
            origin=start+axis*(.107+.194*j)
            ortho=(1 if j%2 else -1)*h
            direction=unit(d*rng.uniform(.36,1.17)+ortho+
                           Z*rng.uniform(-.71,.58))
            extent=width*rng.uniform(.681,1.23)
            broad=extent*rng.uniform(.171,.273)
            normal=unit(Z+.261*d+rng.uniform(-.41,.283)*ortho)
            side=unit(normal.cross(direction),Y)
            face=unit(direction.cross(side))
            k=rng.random()
            stamp=leafColor*rng.uniform(.771,1.213)
            if self.family==36:
                broad*=.478
            roll=rng.uniform(-.29,.274)
            old=None
            for s in (0.,.227,.508,.782,1.):
                half_span=broad*(.033+.97*sin(s*pi)**.849)*(1.07-.204*s)
                radial=origin+axis*.02+direction*extent*s
                radial+=face*broad*(.344*sin(pi*s)-.498*s*s)+roll*side*broad*s
                row=[]
                for u in (-1,0,1):
                    p=radial+side*(u*half_span)+half_span*face*(.063-.293*abs(u)+roll*u*s)
                    n=face+side*(u*.32-roll*s)+direction*(s*.524-.211)
                    dye=stamp*(.767+.162*s+.013*u+.142*(1.-abs(u)))
                    row.append(self.leaves.v(p,dye,(s,.5+.5*u),k,n))
                if old:
                    for m in range(2):
                        self.leaves.face(old[m],row[m],row[m+1],old[m+1])
                old=row

    def cluster(self,tile,profile,start,axis,width,up,tone,part,aspect=None):
        side=unit(axis.cross(Z),X) if aspect is None else unit(aspect,X)
        self.tips.spray(self.family,tile,profile,start,start+axis,side*width,up,tone,part)

    # Main forks directed around the pavilion. The two sides deliberately
    # have different tips and different clearances under the low branches.
    CAMPHOR=(
        (2.87, -3.37,-1.85,5.74,.181),(3.25, -2.43, 2.48,5.48,.178),
        (3.62,  3.07, 2.09,6.36,.164),(3.86,  3.94,-.82,7.19,.161),
        (4.42,  1.74,-3.59,6.34,.143),(4.73, -.47, 3.67,7.41,.187),
        (4.98, -2.12,-2.58,7.04,.158),(5.46, -3.21, .77,7.68,.128),
        (5.83,  2.58,-2.93,8.29,.161),(6.03,  3.27,  .8,9.05,.131),
        (6.47,   .12, 2.94,9.08,.144),(6.83, -2.53,1.58,9.24,.107),
        (7.26, -2.01,-1.58,9.81,.113),(7.61,  .44,-2.28,10.09,.111),
        (8.24,  2.58,-.481,10.42,.101),(8.61, 1.68,1.61,10.82,.086),
        (9.02,  -.81,1.48,10.53,.084),(9.15,-1.23,-.26,11.18,.073),
        (9.92,   .477,-.58,11.39,.061))
    LOW_ARMS=((1.62, 4.39,.44,1.76,.221),(2.18,4.14,-2.39,2.09,.177),
              (2.48, 4.11,2.28,2.68,.183),(3.31,5.34,-1.83,3.65,.147),
              (4.59, 4.67,1.94,4.63,.124),(2.12,5.23,1.37,1.54,.153),
              (1.77,3.76,-3.24,1.59,.172),(2.94,3.04,3.86,2.69,.141),
              (2.01,4.32,3.53,1.63,.168),(2.23,3.93,-3.47,2.26,.131))
    HONEY=((1.94, 1.53,-1.98,4.63,.126),(2.43,-2.36, .81,4.51,.148),
           (2.69, 2.48, .247,5.24,.134),(3.32,1.13,2.94,5.71,.12),
           (3.47,-1.52,-2.28,5.02,.105),(3.79,2.46,-1.59,6.79,.119),
           (4.16,-1.68,1.92,6.58,.113),(4.47,-2.06,-.63,6.74,.087),
           (4.94, .21,-2.21,7.73,.089),(5.31,2.48,.81,7.58,.084),
           (5.72,-.75,1.82,8.27,.072),(6.08,-1.31,-.86,8.38,.071),
           (6.54, .84,-1.21,8.57,.061),(6.97,1.48,.62,8.91,.053),
           (7.19,-.47,.72,8.97,.049))

    def mantle(self,attach,crook,root,radial,seed,over,golden):
        # Boughs from the old wood carry sheets of last season's smaller
        # leaves below the new flush. Keep these forks attached when the
        # intermediate wooden elbow is simplified away.
        lod=self.lod
        if lod==4:return
        side=Z.cross(radial)
        rng=Random(seed+28571)
        pivot=crook if lod<=1 else attach.lerp(root,.493)
        if golden:
            tint=V((.841,.941,.926))
        elif over:
            tint=V((.954,.882,.846))
        else:
            tint=V((.978,.904,.919))
        rank=smooth(2.71,10.913,root.z)
        leg=unit(root-pivot)
        bend=unit(leg*.659+radial*.516+Z*(-.487 if over else -.372))
        scale=(.521+.175*rank)*(.817 if golden else 1.)*rng.uniform(.881,1.137)
        for m in range(3 if lod<2 else 2):
            cross=side*(1. if m%2 else -1.)
            tip=unit(bend*.688+cross*rng.uniform(.422,1.18)+Z*rng.uniform(-.447,.683))
            axis=tip*scale*rng.uniform(.988,1.624)
            axis.z=max(.444-pivot.z if over else 2.48-pivot.z,axis.z)
            if axis.length<.071:continue
            broad=unit(Z.cross(tip),side)+Z*rng.uniform(-.841,.75)
            dye=tint*rng.uniform(.693,.879)*(.833+.186*rank)
            tile=rng.choice((0,8,9,8,1))
            profile='cupped' if not lod else 'sway' if lod<3 else 'flat'
            self.cluster(tile,profile,pivot,axis,scale*rng.uniform(.937,1.454),
                         radial*.692+cross*.25+Z*.584,dye,rng.random(),broad)
            if lod<=1:self.pencil(pivot,pivot+.716*axis,.0081)

    def edges(self,root,radial,direction,seed,over,golden):
        # A ragged row of short shoots continues sideways through the
        # mature leaves. The low, partially bare crown has finer wood and
        # tighter sprays. Independent forks stay visible after leaf fall.
        lod=self.lod
        if lod==4:return
        rng=Random(seed+801175)
        count=(5,4,4,3)[lod] if golden else (3,3,2,2)[lod]
        if not golden and seed%17<3:return
        span=rng.uniform(.391,.807) if golden else rng.uniform(.514,.996)
        rank=smooth(2.15,8.61,root.z)
        tint=V((.911,.892,.837)) if golden else V((.981,.926,.907))
        tone=tint*(.763+.131*rank)*rng.uniform(.872,1.061)
        wave=Z.cross(radial)
        fork=unit(direction*.614+radial*.377+wave*rng.uniform(-.921,.838)
                  +Z*(rng.uniform(-.374,.287) if over else rng.uniform(-.197,.534)))
        joint=root+fork*span*.527+Z*span*.138
        joint.z=max(joint.z,.471 if over else 2.51)
        self.pencil(root,joint,.011 if golden else .009)
        for j in range(count):
            tip=Random(seed*137+17*j+285)
            sign=1. if j%2 else -1.
            twig=unit(.426*fork+wave*sign*tip.uniform(.517,.977)+Z*tip.uniform(-.531,1.097))
            if golden:twig=unit(twig+Z*.57+sign*wave*.146)
            extent=span*tip.uniform(.43,.984)*(1.084 if lod>=2 else 1.)
            wood=joint if j<2 else root.lerp(joint,.487)
            point=wood+twig*.517*extent
            point.z=max(point.z,.456 if over else 2.71)
            if (point-wood).length<.034:continue
            if golden or lod<2:self.pencil(wood,point,.0065)
            spray=unit(twig+fork*.42+Z*tip.uniform(-.31,.363))
            across=unit(Z.cross(spray),wave)+Z*tip.uniform(-.61,.493)
            tile=tip.choice((0,1,9,8)) if not golden else tip.choice((0,3,1,9))
            shape='sway' if not lod else 'flat'
            start=point if golden or lod<2 else wood
            self.cluster(tile,shape,start,spray*extent,tip.uniform(.87,1.136)*extent,
                         radial*.681+spray*.414+Z*.742,tone*tip.uniform(.819,1.127),
                         tip.random(),across)

    def lower_shoulder(self,end):
        # The lowest lake-side scaffold carries a weeping spray. Keep
        # a separate arch of small twigs around its elbow and leave the
        # underside clear over the paths of the smaller specimens.
        lod=self.lod
        arm=[end,xyz(3.597,.113,4.287),xyz(3.747,-.548,4.093),
             xyz(3.657,-1.027,3.74),xyz(3.391,-1.593,3.469)]
        self.member(arm,.035,.011)
        plan=((1,3.823,.364,3.953),(1,3.291,.251,3.523),
              (2,3.854,-.172,3.365),(2,3.375,-.733,3.324),
              (3,3.992,-.879,3.336),(3,3.982,-1.518,3.683),
              (4,3.417,-2.131,3.497),(4,3.148,-1.769,3.354),
              (1,3.687,.864,3.794),(2,3.814,-.639,3.738),
              (3,3.291,-1.444,4.08),(2,3.274,-.121,3.686))
        for i,(a,x,d,h) in enumerate(plan):
            if lod==4 and i%2:continue
            start=arm[a]
            point=xyz(x,d,h)
            elbow=start.lerp(point,.472)+Z*.123+X*(.046*cos(3.171*i))
            self.member([start,elbow,point],.0181,.0073,2)
            radial=unit(point-start)
            side=unit(radial.cross(Z),Y)
            for j in range((5,5,5,4,2)[lod]):
                rng=Random(173*a+i*349+1791*j)
                left=1 if j%2 else -1
                anchor=point if j<2 else elbow
                ray=unit(radial*.361+side*(left*.611)+X*.431+Z*rng.uniform(-.34,.38))
                lift=rng.uniform(-.158,.369)
                along=unit(ray+Z*lift)
                n=unit(X*.673+Y*.653+side*(left*.351)+Z*rng.uniform(.237,.796))
                extent=rng.uniform(.419,.683)
                if lod==4:extent*=1.344
                across=unit(along.cross(n),side)
                age=rng.random()
                hue=V((1.,.914,.921))*rng.uniform(.647,.887)
                self.pencil(anchor,anchor+along*(.719*extent),.0069)
                for k in range((4,3,3,3,1)[lod]):
                    upper=(k%2==1)
                    tilt=(.086,.572,-.362,.241)[k]
                    s=unit(along+side*(.312*left if upper else -.236*left)+Z*tilt)
                    length=extent*(1. if not k else .714)
                    root=anchor+along*(extent*(.184 if upper else .057))
                    margin=3.491 if lod==4 else 3.361
                    if root.z+s.z*length<margin:
                        s.z=(margin-root.z)/length
                    tile=rng.choice((8,9,8,0)) if lod<2 else rng.choice((8,9,8))
                    if not lod:
                        shape='whorl'
                    elif lod<3 or (lod==3 and k==0):
                        shape='awning'
                    else:
                        shape='fold' if lod<4 else 'flat'
                    self.cluster(tile,shape,root,s*length,length*rng.uniform(1.,1.321),
                                 n+Z*(.268 if upper else -.071),hue*(1.084 if upper else .936),
                                 age,across+Z*rng.uniform(-.351,.18))

    def broadleaf(self):
        old=self.name=='shelter'
        golden=self.name=='honey'
        lod=self.lod
        if golden:
            self.trunk([(0,0,-.736),(0,0,.099),(.061,.03,.81),(.173,.09,1.71),
                        (.31,-.164,3.08),(.616,-.081,4.19),(.26,-.314,5.58),
                        (.285,-.427,6.32),(.701,-.388,7.94)],
                       [.382,.345,.272,.213,.174,.152,.117,.079,.047],17832)
            plan=self.HONEY
        else:
            self.trunk([(0,0,-.819),(0,0,.086),(.036,-.047,.71),(.114,-.076,1.497),
                        (.372,.029,2.774),(.126,.171,3.787),(-.136,.13,5.26),
                        (.16,-.24,6.66),(.63,-.38,8.12),(.32,.05,9.24),(.29,-.097,10.87)],
                       [.532,.514,.414,.362,.317,.281,.231,.173,.119,.097,.042],589 if old else 379)
            extra=self.LOW_ARMS if old else (
                (3.18,3.96,.64,4.79,.142),(3.78,3.97,-1.19,5.87,.129),
                (4.12,4.38,1.25,6.17,.145),(5.58,4.57,.11,7.44,.136),
                (6.19,3.86,1.63,8.22,.132),(5.29,4.11,-1.046,7.19,.112),
                (5.98,4.04,.649,7.98,.117))
            plan=self.CAMPHOR+extra
        for i,(z,x,d,h,thick) in enumerate(plan):
            seed=19210+i*5987+(589 if old else 0)
            rng=Random(seed)
            over=old and i>=len(self.CAMPHOR)
            if self.name=='laurel':
                # The lake-facing shoulder dips over the lower eave, then
                # turns up before the roof finial. Its two low forks stop
                # short of the raised corner of the pavilion.
                shoulder=smooth(2.28,4.08,x)
                x-=.691*shoulder
                h-=shoulder*(.392+.421*smooth(4.7,7.68,z))
            start=self.at(z)
            end=xyz(x,d,h)
            line=unit(end-start)
            radial=unit(V((x,-d,0)))
            side=radial.cross(Z)
            bend=rng.uniform(-.71,.63)*side
            lift=Z*(1.24 if over else rng.uniform(-.32,.53))
            elbow=start.lerp(end,.231)-bend*.29+lift*.59+Z*.21
            middle=start.lerp(end,.487)+bend*.62+lift
            spur=start.lerp(end,.773)+bend*.88+lift*.61
            fork=[start,elbow,middle,spur,end]
            self.member(fork,thick,.026 if golden else .036)
            if self.name=='laurel' and i==len(self.CAMPHOR):
                self.lower_shoulder(end)
            count=7 if golden else 8
            for j in range(count):
                if lod==4 and j%2:continue
                sprig=Random(seed+j*3641+371)
                attach=middle if j<2 else spur if j<4 else end
                turn=j*gold+.741*i+sprig.uniform(-.43,.367)
                tilt=sprig.uniform(-.697,.11) if over else sprig.uniform(-.626,1.224)
                direction=unit(.481*radial+orient(turn)+tilt*Z)
                length=sprig.uniform(.782,1.59)*(.87 if golden else 1.)
                point=attach+length*direction
                point.z=max(.79 if over else 3.39 if golden else 4.15,point.z)
                crook=attach.lerp(point,.49)+side*sprig.uniform(-.19,.16)+Z*sprig.uniform(.073,.231)
                if lod<=1:
                    self.member([attach,crook,point],.047 if golden else .062,.011,2)
                else:
                    self.pencil(attach,point,.034 if golden else .047)
                self.clusterlet(point,direction,radial,turn,seed+j*233,over,golden,bank=True)
                self.mantle(attach,crook,point,radial,seed+j*233,over,golden)
                self.edges(point,radial,direction,seed+j*233,over,golden)
                if (not lod and j%2==0) or (lod in (1,2,3) and j==3 and not golden):
                    self.clusterlet(crook,direction,radial,turn+.419,seed+j*2791,over,golden,True,bank=True)

    def clusterlet(self,root,direction,radial,turn,seed,over,golden,interior=False,
                   spread=1.,luminance=1.,bank=False):
        # The terminal crown sits around its woody tip. Layer curved leaf
        # whorls tangentially about it, rather than radiating blades from
        # one point. Height, age and exposure vary at the branch scale.
        lod=self.lod
        rng=Random(seed+1167)
        count=(8,8,7,5,3)[lod] if not interior else 3
        if golden and lod<4:
            count-=1
            if bank and not interior and lod>=2:count-=1
        elif bank and not golden and not interior and lod in (2,3):
            count-=1
        rank=smooth(2.67,10.811,root.z)
        scale=(1.,1.017,1.041,1.114,1.357)[lod]
        if golden:scale*=.87
        if over:scale*=.913
        if interior:scale*=.673
        length=spread*scale*rng.uniform(.791,1.413)
        if bank and not golden:
            length*=.898+.093*sin(1.919*root.z+.734*root.y)
        elif bank and golden:
            length*=.883
        cloud=length*(.744+.177*rank)
        center=root+.159*direction*length+orient(turn+.261)*(.064*length)
        center.z+=(-.19 if over else .096)*length
        base=(.624+.217*rank)*rng.uniform(.811,1.121)
        if over:base*=.942
        if interior:base*=.84
        tint=V((.912,.929,.921)) if golden else V((.964,.965,.942))
        pigment=tint*(base*luminance)
        for m in range(count):
            cut=Random(seed+5483*m+823)
            a=turn+gold*m+cut.uniform(-.47,.419)
            top=(-.981,.229,.814,-.215,.612,-.504,.087,.438)[m]
            cap=unit(orient(a)*.971+Z*(1.47*top)+direction*.278)
            axis=unit(Z.cross(cap),X)
            tilt=cut.uniform(-1.016,1.072)
            axis=axis*cos(tilt)+cap.cross(axis)*sin(tilt)
            side=axis.cross(cap)
            depth=cut.uniform(.166,.512)*cloud
            long=length*cut.uniform(.852,1.35)
            broad=long*cut.uniform(.893,1.288)
            midpoint=center+cap*depth
            # The tip settles under its own weight. Do not let sprays fall
            # through the surface on the two low overhanging branches.
            midpoint.z=max(.578 if over else 2.673 if golden else 3.381,midpoint.z)
            if bank and lod:
                # The fresh growth extends along a broad branch. Stagger
                # new twigs about the mature wood, with a flatter underside.
                cross=Z.cross(radial)
                midpoint+=cross*cloud*(.196*sin(a*2.33+turn)+.13*cap.dot(cross))
                midpoint.z-=.23*depth*cap.z
                broad*=1.088+.213*sin(a+turn)
                long*=1.077-.121*cos(2.*a)
            start=midpoint-axis*(long*.481)
            exposure=(.953+.116*cap.z+.048*cap.dot(radial))*cut.uniform(.934,1.093)
            hue=V((1.,.971,.873)).lerp(V((.923,.953,1.)),cut.random())
            tone=pigment*hue*exposure
            normal=unit(cap*.318+radial*.669+Z*(.446+.173*rank)+direction*.452)
            if not lod:
                profile='whorl'
            elif lod<4:
                profile='round'
            else:
                profile='flat'
            if bank:
                if 0<lod<4:profile='awning'
                if golden and lod==3 and m%2:profile='sway'
                if lod:normal=unit(cap*.531+radial*.594+Z*(.339+.119*rank)+direction*.223)
                if golden:tone*=V((.977,.948,.972))
                else:
                    tone*=V((1.085,.972,.981))
                    tone*=.93+.193*(1.-rank)-.083*cap.z
            tile=cut.choice((0,1,8,9)) if lod==0 else cut.choice((8,9,9,8,8,8,0,1))
            identity=cut.random()
            if bank and lod>0:
                if tile in (0,1):tile=8
                if golden and m%2:tile=10
            if bank and 0<lod<4:
                # Break the largest tips into two slightly offset, folded
                # sprays on the same twig. The back leaves are dimmer.
                scale=max(long,broad)
                if profile=='awning' and (scale>1.631 or (m%2 and scale>1.27)):
                    spread=Random(seed+9953*m+3923)
                    pivot=midpoint-axis*.134*long
                    for j in (-1,1):
                        blade=unit(axis+side*(.26*j)+cap*spread.uniform(-.358,.331))
                        lateral=unit(side+cap*(.287*j)+axis*spread.uniform(-.281,.382))
                        leg=long*spread.uniform(.653,.893)
                        size=min(1.114,broad*spread.uniform(.579,.763))
                        eye=pivot+side*(.169*broad*j)-blade*(leg*.336)
                        bend=unit(normal+cap*.233+side*(.263*j))
                        pigment2=tone*(1.041 if j==1 else .863)
                        leaf=tile if j==1 else spread.choice((8,9,9))
                        self.cluster(leaf,'fold',eye,leg*blade,size,bend,pigment2,identity,lateral)
                    if lod<3:
                        self.pencil(root,pivot,.0098)
                    continue
            if lod<3:
                self.pencil(root,start+.171*long*axis,.0089)
            self.cluster(tile,profile,start,axis*long,broad,normal,tone,identity,side)
            if not lod and not interior and m%5==0:
                self.simple_leaves(root+.52*(midpoint-root),axis*.267,
                                   .138 if not golden else .111,tone,seed+m*71)

        # A few smaller, younger shoots grow through the mature leaves.
        # They deliberately fork off-centre and form narrow gaps between
        # neighbouring branches without changing the overall crown radius.
        if lod<4 and not interior and rng.random()<.773:
            young=unit(.711*direction+.43*radial+orient(turn+.781)
                       +Z*rng.uniform(-.571,.749))
            axis=unit(young.cross(Z),X)
            length*=rng.uniform(.579,.858)
            eye=root+.739*young*length+.067*axis
            end=root+length*young+Z*rng.uniform(-.073,.097)
            if end.z<.23:return
            self.pencil(root,eye,.0098)
            self.pencil(eye,end,.0056)
            for j in range(2):
                ray=unit(young*.736+axis*(1 if j==0 else -.74)+Z*rng.uniform(-.577,.896))
                p=eye if j==0 else end
                span=rng.uniform(.186,.367)
                tone=pigment*V((1.,1.,.903))*rng.uniform(.946,1.121)
                self.cluster(j,'flat' if lod>=2 else 'sway',p,ray*span,span*1.09,
                             Z+.657*young,tone,rng.random(),axis+Z*rng.uniform(-.714,.663))
                if lod<=1:
                    self.pencil(p,p+.712*span*ray,.0038)

    def needles(self,start,bend,wrist,radial,t,seed):
        # Inside the live whorl the smaller second-year shoots turn back
        # towards the stem. Scattered sprays on the underside droop between
        # successive boughs. Leave the bare stubs and the leading tip open.
        lod=self.lod
        if lod==4 or t>.896:return
        side=radial.cross(Z)
        rng=Random(seed+45581)
        strength=(.54+.46*smooth(0.,.247,t))*(1.-.849*smooth(.603,.948,t))
        for m in range(4 if lod==0 else 3 if lod<=2 else 2):
            inside=m==1 or m==3
            if inside:
                pivot=start.lerp(bend,rng.uniform(.321,.926))
            else:
                pivot=bend.lerp(wrist,rng.uniform(.03,.218) if m==0 else rng.uniform(.421,.834))
            sign=(-1 if seed%2 else 1)*(1 if m in (0,3) else -1)
            direction=unit(radial*rng.uniform(-.64 if inside else -.072,.341 if inside else .946)
                           +side*sign*rng.uniform(.677,1.34)+Z*rng.uniform(-1.154,.288))
            span=strength*rng.uniform(.716,1.067)*(1.,1.,1.106,1.193)[lod]
            end=pivot+direction*span
            age=rng.random()
            dye=V((.984,.964,.941))*(.687+.112*age+.018*t)
            if lod<3:self.pencil(pivot,end,.0117-.0031*t)
            if lod==3 and t>.687 and (seed+m)%3==1:continue
            normal=unit(Z*1.21+direction*.211+.381*radial)
            up=unit(direction.cross(Z),side)+Z*rng.uniform(-.657,.917)
            self.cluster(rng.choice((7,6)) if lod==0 else rng.choice((9,14,8,8)),
                         'sway' if lod<2 else 'flat',pivot,end-pivot,
                         span*rng.uniform(.897,1.247),normal,dye,rng.random(),up)
            for k in range(2 if lod<2 else 1):
                ray=unit(direction*.131+(1 if k else -1)*up-Z*rng.uniform(.493,1.64))
                sway=pivot.lerp(end,rng.uniform(.127,.806))
                extent=span*rng.uniform(.682,.971)
                self.cluster(6 if lod<2 else rng.choice((14,8,9)),'flat',
                             sway,ray*extent,extent*.91,normal+ray*.17,
                             dye*rng.uniform(.876,1.116),rng.random(),side)

    def wings(self,end,radial,side,t,seed):
        # A few of the laterals carry an outward overhang before the tips
        # turn skyward. Develop several unequal forks at those elbows,
        # leaving the fine upper leader and the old lower limbs intact.
        if t<.127 or t>.674 or self.lod==4:return
        rng=Random(seed+170539)
        length=rng.uniform(.407,.717)*(1.-.507*smooth(.423,.719,t))
        if self.name!='spire':length*=1.091
        axis=unit(radial+side*rng.uniform(-.597,.681)+Z*rng.uniform(-.233,.541))
        elbow=end+axis*length*.856-Z*length*.118
        tip=end+axis*length+Z*length*.112
        self.pencil(end,elbow,.0194-.0067*t)
        self.pencil(elbow,tip,.0114)
        cap=unit(.373*radial+1.173*Z)
        for j in range((6,6,5,5)[self.lod]):
            pick=Random(135*seed+j*251)
            root=tip if j<2 else elbow if j==2 else end.lerp(elbow,.543)
            sign=1 if j%2 else -1
            ray=unit(.411*axis+sign*side*pick.uniform(.531,.973)+Z*pick.uniform(-.887,.641))
            spread=pick.uniform(.396,.733)*(.739+.261*length)
            across=unit(ray.cross(Z),side)+Z*pick.uniform(-.792,.736)
            dye=V((.971,.942,1.02))*pick.uniform(.623,.86)
            if self.name!='spire':dye*=1.113
            if self.lod<=1:self.pencil(root,root+.73*spread*ray,.0051)
            self.cluster(pick.choice((6,8,9,14)), 'sway' if not self.lod else 'flat',
                         root,ray*spread,spread*pick.uniform(.837,1.186),
                         cap+.217*ray,dye,pick.random(),across)

    def fork(self):
        # A subordinate leader, older than the lateral branches, shares the
        # lower bole with the windward form. The shallow crook remains visible
        # when the needles fall. Never move the tree's registered root or tip.
        lod=self.lod
        shaft,widths=fork_leader(self.at(5.79))
        self.wood.strand(shaft,widths,
                         (11,8,5,3,2)[lod],self.bark*.887,steps=2 if lod<2 else 1,
                         grain=.41 if lod<2 else 0.)
        # Weaker branches on the crowded side of the fork, larger whorls
        # over the opening. The strongest hanging sprays sit below mid-height.
        for i in range(46):
            seed=133721+341*i
            rng=Random(seed)
            t=(i+rng.uniform(.05,.946))/46.
            h=7.068+10.286*t
            for a,b in zip(shaft,shaft[1:]):
                if b.z>=h:
                    pivot=a.lerp(b,(h-a.z)/(b.z-a.z))
                    break
            psi=gold*i+rng.uniform(-.256,.353)
            v=orient(psi)
            side=v.cross(Z)
            l=ip((.65,1.04,1.71,1.87,1.75,1.824,1.683,1.387,1.117,.723,.132),t)
            l*=rng.uniform(.778,1.169)*(1.-.327*smooth(-.093,.916,v.y+.37*v.x))
            end=pivot+l*(v+side*rng.uniform(-.245,.254)+Z*rng.uniform(.084,.672))
            elbow=pivot.lerp(end,.57)+Z*l*rng.uniform(-.256,-.09)+side*l*rng.uniform(-.115,.161)
            if lod<3:
                self.member([pivot,elbow,end],.038-.026*t,.0047,2)
            elif lod==3:
                self.wood.strand([pivot,elbow,end],[.042-.023*t,.026-.013*t,.0117],2,self.bark*.862)
            else:
                self.pencil(pivot,end,.045-.019*t)
            if (i%4==1 and t<.41) or (v.y>.65 and i%7==4):
                continue
            for j in range((6,6,5,5,3)[lod]):
                random=Random(seed+19841+191*j)
                anchor=end if j<2 else elbow if j in (2,3) else pivot.lerp(elbow,.611)
                sign=1 if j%2 else -1
                lift=random.uniform(-.972,.736)+.557*smooth(.528,.925,t)
                ray=unit(v*random.uniform(.241,1.023)+sign*side*random.uniform(.557,1.02)+Z*lift)
                span=random.uniform(.573,.976)*(1.-.562*smooth(.768,.994,t))
                spread=span*(1.,1.,1.076,1.14,1.46)[lod]
                tip=anchor+ray*spread
                twig=unit(ray.cross(Z),side)+Z*random.uniform(-.653,.735)
                tone=V((.919,.676,.807))*random.uniform(.723,.956)
                cap=unit(.329*ray+Z*1.137+.411*v)
                if lod<3:
                    self.pencil(anchor,tip,.012-.007*t)
                tile=random.choice((6,7,14)) if lod<2 else random.choice((8,8,9,14))
                self.cluster(tile,'cypress' if not lod else 'sway' if lod==1 else 'flat',
                             anchor,tip-anchor,spread*random.uniform(.832,1.185),cap,
                             tone,random.random(),twig)
                for m in range((3,3,2,2 if j<3 else 1,0)[lod]):
                    inward=unit(twig*(1. if m%2 else -1.)+.156*v+Z*random.uniform(-1.51,.436))
                    attach=anchor.lerp(tip,(.384,.682,.753)[m])
                    scale=spread*random.uniform(.628,.972)
                    across=unit(inward.cross(v),side)+v*random.uniform(-.82,.94)
                    self.cluster(random.choice((6,6,9,14)), 'sway' if lod==0 else 'flat',
                                 attach,inward*scale,scale*random.uniform(.657,.996),cap+inward*.291,
                                 tone*random.uniform(.82,1.079),random.random(),across)

    def copper(self):
        # The windward leader is straighter and taller. Its companion has
        # an offset tip and a retrenched lower crown with more sky between.
        lean=self.name in ('bronze','twin-spire')
        lod=self.lod
        line=[(0,0,-.751),(0,0,.137),(.026,-.034,.787),(.068,-.016,2.68),
              (-.055,.037,5.94),(-.092,.071,8.71),(-.017,-.021,11.46),
              (.104,-.125,14.13),(.227,-.089,16.39),(.193,.021,17.723)]
        if lean:
            line=[(x+.79*smooth(6.,15.,z),d-.37*smooth(2.,15.,z),z) for x,d,z in line]
        self.trunk(line,[.41,.344,.277,.186,.122,.092,.063,.047,.027,.0061],849 if lean else 131)
        base=83710 if lean else 4931
        count=81 if lean else 97
        crown=([.81,1.53,2.21,2.59,2.31,1.87,1.63,1.38,1.02,.536,.117]
               if lean else [1.16,2.03,2.36,2.24,2.56,2.48,1.91,1.76,1.13,.624,.072])
        for i in range(count):
            seed=base+i*2873
            rng=Random(seed)
            t=max(0.,min(1.,(i+rng.uniform(-.37,.47))/(count-1)))
            if i<8 and lean and i%2:
                continue
            z=3.42+13.98*t
            a=gold*i+rng.uniform(-.49,.46)
            radial=orient(a);side=radial.cross(Z)
            start=self.at(z)
            length=ip(crown,t)*rng.uniform(.796,1.136)
            if lean:
                length*=1.+.112*cos(a*3-.371)
            turn=side*length*rng.uniform(-.173,.18)
            slope=rng.uniform(-.21,.621)*(1.-t)+.553*smooth(.48,.836,t)
            end=start+radial*length+Z*(length*slope+.071)+turn
            bend=start.lerp(end,.343)+turn*.31+Z*length*rng.uniform(-.107,.014)
            wrist=start.lerp(end,.727)-turn*.29+Z*length*rng.uniform(-.103,-.016)
            arm=[start,bend,wrist,end]
            thickness=.052-.033*t
            if lod<2:
                self.member(arm,thickness,.008,2)
            elif lod==2:
                for k in range(3):
                    self.pencil(arm[k],arm[k+1],thickness*(1.-.318*k))
            elif lod==3 and .276<t<.927:
                # Use a continuous pair of tapered strips for the elbow.
                # A single triangle breaks when the light grazes the whorl.
                self.wood.strand(arm,[thickness*r for r in (1.06,.861,.623,.367)],2,self.bark*.871)
            else:
                self.pencil(start,bend,thickness)
                self.pencil(bend,wrist,thickness*.721)
                self.pencil(wrist,end,thickness*.42)
            older=(z<5.14 and i%4==0)
            # The lower whorls retain bare woody tips, even after leaf fall.
            if older:
                if lod<4:
                    self.pencil(wrist,wrist+.32*side+.172*radial,.012)
                continue
            self.needles(start,bend,wrist,radial,t,seed)
            if i%3!=1:self.wings(end,radial,side,t,seed)
            members=(8,8,7,7,4)[lod]
            for j in range(members):
                pick=Random(seed+2357*j+13)
                sign=1. if j%2 else -1.
                root=end if j<2 else wrist if j<5 else bend
                if lod==4 and j==2:root=wrist
                tilt=pick.uniform(-.751,.428)+.73*smooth(.56,.891,t)
                d=unit(radial*pick.uniform(.362,.941)+sign*side*pick.uniform(.38,1.04)+tilt*Z)
                length=pick.uniform(.426,.871)*(.86+.172*sin(pi*t))
                if j<2:
                    length*=.894
                length*=(1.,1.,1.087,1.106,1.42)[lod]
                length*=1.-.56*smooth(.814,1.,t)
                tip=root+d*length
                tip.z=min(tip.z,17.794-.19*abs(d.x))
                reach=tip-root
                if reach.length<.074:continue
                if (lod==2 or lod==3 and .347<t<.897) and j<2:
                    # Outer shoots carry two lateral sprays. Preserve that
                    # 3D junction even if the terminal card turns edge-on.
                    self.wood.strand([root,tip],[.0161-.0029*t,.0062],2,self.bark*.903)
                elif lod<4:
                    self.pencil(root,tip,.0127-.0057*t)
                # A small tangent fan grows on each side of a woody shoot.
                # The profile exposed to the lake has more drooping sprays.
                side2=unit(d.cross(Z),side)
                cap=unit(.161*d+.324*radial+Z*1.28)
                shade=(.721+.069*t+.054*cos(a*.68))*pick.uniform(.879,1.126)
                tone=V((.993,.963,1.027))*shade*(1.197-.241*smooth(.034,.767,t))
                if lean:tone*=1.104
                tone*=V((1.,.941,.943))*(1.039+.053*smooth(.315,.811,t))
                profile='cypress' if lod==0 else 'sway' if lod==1 else 'flat'
                tile=pick.choice((6,7,14,6,9)) if lod<=1 else pick.choice((6,8,9,14))
                width=length*pick.uniform(.66,.913)*(1.-.278*smooth(.516,.787,t))
                if j>=2:
                    width*=1.217-.149*smooth(.713,.974,t)
                    if lod>1 and j in (2,5,6):tile=8
                age=pick.random()
                self.cluster(tile,profile,root,reach,width,cap,tone,age,side2+Z*pick.uniform(-.51,.47))
                if lod==4:continue
                n=(4,3,3,2)[lod]
                for k in range(n):
                    if lod==3 and k==1 and j>=4: continue
                    twig=Random(seed+21271*j+k*429+97)
                    point=root.lerp(tip,(.326,.664,.49,.831)[k])
                    low=k==0 and t<.841
                    dy=twig.uniform(-1.79,-.71) if low else twig.uniform(-.63,1.67)
                    ray=unit(.317*d+side2*(1 if k%2 else -1)+Z*dy)
                    run=length*twig.uniform(.547,1.016)*(1.131 if low else .941)*(1.-.139*smooth(.548,.799,t))
                    across=unit(ray.cross(side2),radial)+Z*twig.uniform(-.812,.643)
                    if not lod and k<2:
                        self.pencil(point,point+ray*(run*.89),.0046)
                    tile=twig.choice((6,6,14)) if lod<2 else twig.choice((6,8,14,9))
                    self.cluster(tile,'sway' if not lod else 'flat',point,ray*run,
                                 run*twig.uniform(.539,.963),cap+.216*ray,
                                 tone*twig.uniform(.831,1.062),age,across)

    # An older willow, with lower limbs projecting towards water. The
    # sheltered and exposed sides deliberately bear different drop lengths.
    WILLOW=((1.81,2.95, .64,3.24),(2.17,2.64,-1.09,3.19),(2.38,3.31,-.22,3.87),
            (2.59,.36,1.37,3.76),(2.84,-1.97,.68,3.89),(3.02,-1.83,-.74,3.79),
            (3.26,.58,-1.31,4.17),(3.37,2.33,.98,4.52),(3.64,2.52,-.68,4.77),
            (3.89,-1.13,.99,4.68),(4.19,-1.62,-.69,5.02),(4.71,.87,.11,5.48),
            (2.71,4.49,-.476,4.21),(3.3,4.79,-.331,5.04),(4.27,1.28,1.14,5.17),
            (3.73,-2.27,.226,4.23))
    def willow(self):
        lod=self.lod
        self.trunk([(0,0,-.731),(0,0,.121),(.034,.132,.846),(-.115,.498,1.783),
                    (.011,.733,2.83),(.111,.914,3.469),(.337,.879,4.22),
                    (.213,.681,4.783),(.147,.717,5.47)],
                    [.33,.277,.197,.161,.132,.104,.091,.062,.028],788)
        for i,(z,x,d,h) in enumerate(self.WILLOW):
            seed=9947+i*749
            rng=Random(seed)
            start=self.at(z)
            d=.514+.697*d
            end=xyz(x,d,h)
            radial=unit(V((x,-d,0)))
            side=Z.cross(radial)
            bend=side*rng.uniform(-.314,.281)
            middle=start.lerp(end,.563)+Z*rng.uniform(.216,.698)+bend
            wrist=start.lerp(end,.823)+Z*rng.uniform(.137,.391)-.27*bend
            self.member([start,middle,wrist,end],rng.uniform(.049,.088),.015)
            count=(9,8,8,7,4)[lod]
            for j in range(count):
                seedling=seed+j*4927
                shoot=Random(seedling)
                node=end if j<4 else wrist if j<6 else middle
                a=j*gold+.31*i+shoot.uniform(-.61,.54)
                direction=unit(orient(a)+.462*radial)
                length=shoot.uniform(.513,1.35)
                v=direction*length
                v.y*=.614
                v.z=shoot.uniform(-.522,.251)
                root=node+v
                elbow=node+.481*v+Z*shoot.uniform(.112,.323)
                if lod<2:
                    self.member([node,elbow,root],.018,.006,2)
                elif lod<4:
                    self.pencil(node,elbow,.021)
                    self.pencil(elbow,root,.011)
                else:
                    self.pencil(node,root,.022)
                tint=V((.861,.969,.932))*shoot.uniform(.701,1.116)*(.671+.056*node.z)
                cap=unit(direction+.927*Z)
                roof=unit(direction+Z*shoot.uniform(-.33,.831))
                self.cluster(1 if lod<3 else 8,'sway' if lod<3 else 'flat',
                             node,roof*length,length*.974,cap,tint*.96,shoot.random(),
                             side+Z*shoot.uniform(-.471,.897))
                # A real arc with its origin on the branch carries each
                # fan. Individual tips separate into unequal rivers of leaf.
                for k in range((6,6,5,4,2)[lod]):
                    claw=Random(seedling+k*7919+93)
                    startDrop=root if k%3 else elbow
                    outward=unit(.53*direction+orient(a+k*gold*.84))
                    reach=smooth(.857,3.741,startDrop.x)
                    lowest=2.18-1.919*reach
                    flow=claw.uniform(.883,3.99)+.493*reach
                    drop=min(flow,max(.297,startDrop.z-lowest-claw.uniform(.02,1.297)))
                    # Waterward annual switches bear most of their reach
                    # beyond the permanent woody fork, visible from T02.
                    foot=startDrop+outward*claw.uniform(.146,.731)-Z*drop
                    foot.y+=claw.uniform(.341,1.417)*reach
                    v=foot-startDrop
                    outward=unit(V((v.x,v.y,0.)),X)
                    tip=v.length
                    reachXY=max(.059,V((v.x,v.y,0.)).length)
                    curve=min(.973*reachXY,.291*abs(v.z)*tip/reachXY)
                    d=unit(v)
                    arc=unit(outward-d.dot(outward)*d)*curve
                    def twig(t):
                        return startDrop+v*t+arc*(1.-(1.-t)**4-t)
                    q=twig(.313)
                    width=min(tip*.996,claw.uniform(.357,.715))*[1.,1.,1.037,1.171,1.641][lod]
                    if lod==0 or (lod<=2 and k<2):
                        if lod<=1:
                            self.wood.strand([twig(t) for t in (.0,.162,.336,.581,.804,1.)],
                                             [.0037,.0033,.0029,.0024,.0017,.00091],1,self.bark*.834)
                        else:
                            self.pencil(startDrop,q,.0039)
                            self.pencil(q,foot,.0027)
                    density=4 if k%3==0 else 5
                    profile=('pendant','pendant','curl','sway','flat')[lod]
                    across=unit(side+radial*claw.uniform(-1.527,1.51))
                    cap=unit(.72*Z+direction*.419+outward*.269)
                    if profile=='pendant':
                        across=unit(v.cross(outward),across)
                        cap=unit(Z+.327*outward)
                    tone=tint*claw.uniform(.721,1.119)
                    self.cluster(density,profile,startDrop,v,width,cap,tone,claw.random(),across)
                    if not lod and k<=1:
                        self.simple_leaves(q,v*.129,.112,tone,seedling+k)

    def finish(self,root,key,materials):
        tree=self.bole.finish('主干 · '+key,root,key,materials)
        self.wood.finish('骨架 · '+key,root,key,materials)
        self.leaves.finish('末梢单叶 · '+key,root,key,materials)
        self.tips.finish(root,key)
        if tree and not self.lod:
            tree['pivot']='Trunk centre at registered ground height'
            tree.shape_key_add(name='原木')
            flare=tree.shape_key_add(name='根颈起伏')
            for i,v in enumerate(self.bole.p):
                p=V(v)
                if p.z>1.05:continue
                base=self.at(p.z)
                ray=p-base
                angle=atan2(ray.y,ray.x)
                shift=(.021+.046*cos(5*angle+.476))*(1.-smooth(-.11,1.05,p.z))
                flare.data[i].co+=unit(ray,X)*shift
            flare.slider_min=-1.
            flare.value=.291
            tree['goal']='枯梢、虬根和树皮细节为艺术推定。过水长枝朝局部 +X。'
        return tree

def create(name,lod,root,materials):
    tree=Tree(name,lod)
    if name in ('laurel','shelter','honey'):
        tree.broadleaf()
    elif name in ('spire','bronze','twin-spire'):
        tree.copper()
        if name=='twin-spire':
            tree.fork()
    elif name=='salix':
        tree.willow()
    else:
        raise KeyError(name)
    return tree.finish(root,f'{name}-{lod}',materials)

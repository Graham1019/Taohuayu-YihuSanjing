"""Dawn redwoods behind the pavilion: four profiles in local E/N/Z metres.

Rebuild only into a fresh destination. To retain later manual edits, export
WestStand.blend directly. The original fluted bases are local, editable
copies of the wood in Grove.blend. No external library is needed at run time.
"""
import sys, argparse
from math import sin,cos,atan2,pi
from random import Random
from pathlib import Path
import bpy
from mathutils import Quaternion
import numpy as np

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent)]
from atelier import Sheet, V, Z, gold, unit, orient, smooth, collection, clear_browser_history
from habit import HABITS, STEMS, OUTWARD
from lamina import Crown
import internodes
from materials import folio, cortex
from grow import camera

# Local coordinates are separate from the runtime transform. This table
# identifies their four reference trees, their old root meshes, the open side and seed.
TREES={
    'qy-arch':('拱桥外 · 偏锋','bronze',4367191,1.341, .243,(-1696.76099,1.02502024,-903.77002),-18.),
    'qy-ridge':('檐后 · 高梢','spire',5127727,1.362,-2.916,(-1733.18604,.60137540,-908.25702),179.),
    'qy-hollow':('檐后 · 隙间','spire',6512731,1.197,1.461,(-1728.5,.99488014,-907.50),42.),
    'qy-brink':('檐后 · 圆肩','spire',7835291,1.214,2.881,(-1726.22998,1.00473523,-909.),133.),
}
# Map the old boughs to the inferred habit. Heights refer to the main
# stem, reach to the end of the woody first-order branch, before its
# laterals. Each row is height, reach, rise, vigour, spray scale.
CONTROLS={
    'qy-arch':(
        (3.4, .93,-.16,.58,.90),(5.2,1.41,-.06,.82,.94),
        (7.6,1.97, .33,.88,.96),(9.4,1.86, .53,.82,.93),
        (11.,1.54, .62,.76,.89),(12.6,1.27,.71,.76,.90),
        (13.5,1.01,.72,.80,.90),(14.4,.98,.67,.79,.86),
        (15.2,.74,.60,.73,.85),(16.2,.57,.53,.85,.80),
        (16.9,.32,.36,.82,.80),(17.4,.11,.22,.79,.76)),
    'qy-ridge':(
        (3.4,1.08,-.23,.67,.86),(5.0,1.64,-.03,.85,.95),
        (7.1,1.76,.24,.93,.97),(9.0,1.65,.43,.92,.95),
        (11.,1.28,.59,.99,.94),(12.5,1.08,.67,.98,.90),
        (13.9,.82,.71,.96,.89),(14.7,.56,.69,.94,.88),
        (15.7,.36,.56,.94,.78),(16.6,.25,.47,.94,.76),
        (17.1,.12,.33,.84,.70),(17.4,.07,.18,.89,.67)),
    'qy-hollow':(
        (3.4,.81,-.24,.56,.87),(5.2,1.45,-.09,.77,.91),
        (7.3,1.51,.19,.81,.92),(9.2,1.48,.41,.83,.87),
        (11.,1.29,.47,.81,.85),(12.2,.95,.59,.72,.84),
        (13.4,.75,.64,.67,.80),(14.5,.66,.56,.69,.82),
        (15.5,.41,.63,.73,.80),(16.3,.32,.55,.81,.77),
        (17.1,.14,.31,.79,.74),(17.4,.07,.19,.77,.68)),
    'qy-brink':(
        (3.4,1.01,-.14,.59,.91),(5.1,1.58,-.08,.76,.92),
        (7.3,1.82,.21,.84,.94),(9.2,1.69,.39,.88,.91),
        (11.,1.31,.54,.77,.86),(12.8,1.22,.76,.73,.86),
        (13.7,.96,.76,.76,.91),(14.6,.89,.83,.71,.89),
        (15.7,.83,.65,.81,.90),(16.5,.63,.61,.81,.84),
        (17.1,.42,.37,.82,.80),(17.4,.19,.15,.84,.77)),
}

def profile(name,z,controls=CONTROLS):
    rows=controls[name]
    if z<rows[0][0]:return rows[0][1:]
    for a,b in zip(rows,rows[1:]):
        if z<=b[0]:
            s=(z-a[0])/(b[0]-a[0])
            return tuple(x+s*(y-x) for x,y in zip(a[1:],b[1:]))
    return rows[-1][1:]

def whorls(name,trees=TREES,controls=CONTROLS):
    """Recover first-order sockets and angular order from arbor.Tree.copper."""
    label,stock,salt,_,_,_,_=trees[name]
    bent=stock=='bronze'
    base=83710 if bent else 4931
    count=81 if bent else 97
    for i in range(count):
        rng=Random(base+2873*i)
        t=max(0.,min(1.,(i+rng.uniform(-.37,.47))/(count-1)))
        if i<8 and bent and i%2:continue
        z=3.42+13.98*t
        a=gold*i+rng.uniform(-.49,.46)
        length,inc,fill,size=profile(name,z,controls)
        length*=rng.uniform(.796,1.136)
        if bent:length*=1.+.112*cos(a*3-.371)
        a-=atan2(rng.uniform(-.173,.18),1.)
        inc+=length*rng.uniform(-.37,.285)*(1.-.7*t)
        # The shaded side grows less in a competing stand. Suppress
        # interior growth in the thinner tree, keep the high leader.
        vigour=Random(salt+i*517)
        d=orient(a)
        allowance=1.
        if name=='qy-hollow':
            allowance-=.18*max(0.,d.x)**2
            if 10.<z<15.7 and i%7==4:fill*=.51
        if name=='qy-brink':
            allowance-=.186*max(0.,d.x)**2*(1.-smooth(12.2,16.8,z))
            if 13.45<z<16.35 and i%4==1:fill*=.49
        if name=='qy-ridge':
            allowance-=.10*max(0.,-d.x)**2
        length*=allowance
        inc=min(17.61-z,inc)
        fill*=vigour.uniform(.845,1.068)
        yield salt+i*10793,i,(i%3),z,a,length,inc,fill

# A few exposed little branches are visible against the sky after needle
# fall. Keep the same axis across the middle and outer transition, with
# two narrow faces in place of a tapered single triangle.
TWIGS={
    8563918:8563971,8574630:8574683,8628222:8628275,8649954:8652654,
    8682787:8682840,8682641:8685341,8693434:8693487,8714939:8717639,
    8715020:8715073,8811703:8811756,7230338:7230391,7305889:7313883,
    7316601:7316654,7370647:7373347,
}

# Shorter paired branches on the existing older wood. Node, deflection
# from parent, pitch, length. Keep the central opening of the rounded
# leader: break the exposed long arcs only at selected elbows.
LATE={
    8785075:((3,-.77,.82,.275),(4,.84,-.32,.216)),
    8817454:((3,.66,.24,.255),),
    8839040:((3,-.88,-.16,.203),),
    8828247:((3,.98,.45,.233),),
    8763489:((2,.52,.36,.216),(4,-.66,.22,.261)),
    8752696:((3,.72,.61,.235),),
    8720317:((3,-.90,.33,.247),),
    8709524:((3,-.61,.72,.319),),
    8731110:((4,.81,.49,.355),),
    8741903:((3,.44,.53,.341),),
    7430136:((3,-.68,.47,.227),),
    7462515:((3,-.63,.37,.147),),
    7451722:((3,-.58,.67,.228),),
    7473308:((3,.673,.51,.187),),
}
# Subordinate flushes shelter the slender terminal leader. Each one
# starts on a measured ring interpolation, just below the terminal bud.
PEAKS={
    'qy-brink':((15.72,-1.51,.618,.64),(16.38,-.52,.514,.545),
                (16.95,-1.68,.395,.341),(17.22,3.01,.331,.279),
                (17.41,1.437,.159,.138),(17.50,-.14,.099,.093)),
    'qy-hollow':((16.49,2.11,.238,.429),(16.92,-1.32,.175,.311),
                 (17.41,2.891,.115,.164),(17.49,-.28,.091,.107)),
}

# Oblique sprays on a few exposed branches. Retain the source slot, socket
# and age, releasing only the short secondary axes in the two nearest levels.
OPEN={
    # The two oblique sprays below the crown and the neighbouring pair
    # inside the older whorl. Unfold one drooping side shoot beside them.
    'qy-hollow':{6938899:.413,6938980:-.483,6944299:.124,
                 7079289:-.128,7079342:.256,
                 # Two adjacent sprays and their older crossing pair.
                 7316707:-.386,7316760:.082,7316508:.289,7349341:-.193},
    'qy-arch':{5127849:.618,5127955:-.522,5160175:.781,5214140:.418,5214286:-.781},
    'qy-ridge':{5942297:-.69,5975130:.573,5942443:.481},
    'qy-brink':{20313190:-.567,8207494:-.144},
}
# The oblique arms cross in projection but sit at different depths.
# Alter the direction between their existing nodes without moving a fork.
ARMS={
    5101115:((.116,.144,.118,-.083,.029,.203),4,(-.063,.091,-.092),.316,2),
    5133494:((.216,.079,-.136,.148,.012,-.154),2,(.034,-.088,.057),.139,3),
}

# Two radially exposed twigs. The secondary and its terminal have separate
# taper controls. Their faces almost disappear together from the shore.
# Keep both woody sockets and the seasonal keys of every spray.
# Secondary: terminal, secondary radii, terminal radii.
EXPOSED={
    4977095:(4977148, (.00775,.00673,.00617), (.00604,.00517)),
    5062985:(5063038, (.00454,.00431,.00406), (.00402,.00321)),
}
# The lower shoot rises between its old end points. Samples include the two
# opposite pairs at .32 and .692, so their leaf bases can follow the wood.
LIFT=((.32,(.0116,.0137,.0107)),(.508,(.0136,.0178,.0133)),
      (.692,(.0104,.0151,.0116)))

class Rachis(Sheet):
    # At a grazing view of the upper bough one narrow face loses the
    # basal internode. Retain the second face of the near level on the
    # bearing axis only. The minor twigs still use a single strip.
    cross=False

    def strand(self,path,radii,sides,dye,**options):
        if self.cross:
            sides=2
            self.cross=False
        super().strand(path,radii,sides,dye,**options)

# Reach of a secondary fork, then reach and breadth of its paired short
# shoots. The inside pair shares a narrow gap. Keep the older pair sparser
# towards its tip, with the complete central rachis and all its sockets.
SHELTER={
    6938899:(.924,.801,.794),6938980:(.978,.919,.881),
    6944299:(.856,.762,.817),7079289:(.719,.628,.767),
    7079342:(.783,.722,.808),
    7316707:(.791,.718,.828),7316760:(.864,.771,.832),
    7316508:(.803,.722,.781),7349341:(.859,.773,.811),
    8207494:(.815,.784,.863),
}

# Successive short shoots along two laterals. Use a milder twist near
# the bud, roll the free end more and carry its own weight in local Z.
# Indices refer to the ordered pairs in the original sprig drawing.
# Angles are radians. The second value is the downward pull per metre.
TURN={
    # The exposed pairs on the lowest branch turn clear of their neighbours.
    # The distal shoots curl down and out of one another's shade.
    8207494:{2:(.264,.036),4:(-.248,.052),8:(.288,.067),
             16:(-.241,.091),17:(.464,.092),18:(-.309,.152),19:(-.25,.119),
             25:(.251,.117),26:(-.441,.145),27:(-.185,.153),31:(.408,.185),
             39:(.186,.105),40:(-.284,.152),41:(.314,.196),
             43:(-.303,.136),47:(-.295,.129),48:(-.375,.077),
             49:(.339,.069),51:(.315,.098),53:(-.467,.124),
             58:(-.341,.119),59:(.242,.127),60:(-.214,.161),
             61:(.409,.162),62:(-.467,.153),63:(.277,.077),64:(.387,.102),
             68:(.246,.096),69:(-.269,.134),70:(.326,.163),71:(-.281,.152),
             72:(-.344,.189),75:(-.488,.127),80:(-.249,.069),
             84:(.227,.113),85:(-.357,.177),86:(.314,.158)},
    7316508:{24:(.286,.076),25:(-.282,.112),26:(.313,.127),
             60:(-.262,.139),61:(.233,.147),62:(-.221,.158)},
    7316760:{26:(-.301,.123),27:(.332,.172),28:(-.268,.193)},
    7349341:{57:(.218,.074),58:(-.258,.113),59:(.265,.126)},
    7079289:{35:(-.124,.053),36:(-.203,.084),37:(-.368,.128),
             38:(.118,.08),39:(.423,.096),40:(-.434,.142),
             41:(-.22,.092),42:(.323,.16),43:(-.162,.113),44:(-.416,.065)},
    6938899:{6:(-.215,.131),27:(-.264,.073),29:(-.208,.091),
             52:(-.113,.123),53:(.413,.093),54:(.143,.168),57:(-.419,.146),
             66:(.37,.108),74:(.285,.151),75:(-.332,.064)},
}

# Old opposite shoots shed in small contiguous groups, opening a few
# gaps above the wood. Keep the central axes and all terminal pairs.
# The ordered shoot numbers refer to the same sprig drawing at L0 and L1.
SHED={
    8207494:(9,10,11,22,23,36,37,38,54,55,56,66,67,81,82),
    7316707:(11,12,13,23,24,40,41,42,58,59,70,71,72),
    7316760:(6,7,18,19,20,43,44,45,57,58,59,74,75),
    7316508:(8,9,10,17,18,37,38,39,54,55,67,68,81,82),
    7349341:(8,9,10,19,20,37,38,39,51,52,53,68,69),
}

def shed(sheet,start,missing):
    # Each unfolded shoot has four independent vertices and one face.
    count=(len(sheet.p)-start)//4
    for index in reversed(missing):
        i=start+4*index
        for channel in (sheet.p,sheet.colors,sheet.normals,sheet.part,sheet.uv):
            del channel[i:i+4]
    del sheet.faces[-count:]
    for i in range(start,len(sheet.p),4):
        sheet.face(i,i+1,i+3,i+2)

def shelter(sheet,start,seed):
    _,length,breadth=SHELTER[seed]
    # Each short shoot is laid out base left/right then tip left/right.
    # Leave its midpoint on the bearing wood. Work in local stem space.
    for idx in range(start,len(sheet.p),4):
        a,b,c,d=(V(v) for v in sheet.p[idx:idx+4])
        bud=(a+b)*.5
        end=(c+d)*.5
        tip=bud+(end-bud)*length
        u=(b-a)*(.5*breadth)
        v=(d-c)*(.5*breadth)
        turn=TURN.get(seed,{}).get((idx-start)//4)
        if turn:
            angle,load=turn
            ray=tip-bud
            axis=unit(ray-Z*(load*ray.length))
            pitch=ray.rotation_difference(axis)
            tip=bud+axis*ray.length
            root_turn=Quaternion(axis,.57*angle)@pitch
            tip_turn=Quaternion(axis,angle)@pitch
            u=root_turn@u
            v=tip_turn@v
            for i,q in enumerate((root_turn,root_turn,tip_turn,tip_turn),idx):
                sheet.normals[i]=tuple(q@V(sheet.normals[i]))
        sheet.p[idx:idx+4]=[tuple(p) for p in (bud-u,bud+u,tip-v,tip+v)]

class West(Crown):
    unfolded=OPEN

    def __init__(self,name,lod,profiles):
        super().__init__(name,lod,profiles)
        self.twig=Rachis(32)
        self.height=17.675
        self.bent=name in ('qy-arch','qy-fork','qy-bent')
        self.bark=V((.332,.268,.216) if self.bent else (.361,.276,.219))
        self.bare=0
        self.protected=None
        self.bearing=None
        self.flush=False
        self.squeeze=None
        self.samples=None
        self.arm=None
        self.support=None
        self.bearing_tip=False
        self.petiole=False
        self.follow=None

    def scaffold(self,seed,*args):
        self.arm=ARMS.get(seed)
        super().scaffold(seed,*args)
        self.arm=None

    def grow(self):
        for args in whorls(self.name):
            seed,idx,j,z,azimuth,reach,rise,fill=args
            self.size=profile(self.name,z)[-1]
            if z<5.14 and idx%4==0:
                # Bare lower limbs end at the wood and do not carry new sprays.
                self.bare+=1
                base,_=self.stem(z)
                ray=orient(azimuth)
                q=base+ray*reach+Z*rise
                lateral=Z.cross(ray)
                elbow=base.lerp(q,.54)-.12*reach*Z+lateral*.072
                self.span(self.limbs,[base,elbow,q],[.051,.027,.006],(7,5,3,2,0)[self.lod],self.bark*.92)
                self.span(self.forks,[elbow,elbow.lerp(q,.56)+lateral*.241+Z*.12],[.017,.003],
                          (4,2,1,0,0)[self.lod],self.bark*.826)
                continue
            self.scaffold(*args)
            if seed in LATE:
                line=self.bearing
                for j,(node,delta,rake,length) in enumerate(LATE[seed]):
                    radial=orient(azimuth)
                    direction=unit(orient(azimuth+delta)+Z*rake)
                    self.lateral(11151171+idx*731+j*971,line[node-int(self.lod==4)],direction,length,
                                 radial,.0071,.79,.834,.805,False)
        self.flush=True
        for idx,(z,a,length,rise) in enumerate(PEAKS.get(self.name,())):
            self.size=profile(self.name,z)[-1]
            self.scaffold(12447547+idx*3671+TREES[self.name][2],110+idx,1,
                          z,a,length,rise,.913)
        print('WEST',self.name,self.lod,'boughs',self.scaffolds,'bare',self.bare,
              'laterals',self.secondary,'sprays',self.panels,flush=True)

    def lateral(self,seed,*args):
        if self.name=='qy-arch' and self.lod<4:
            self.support=EXPOSED.get(seed)
        self.protected=TWIGS.get(seed)
        self.terminal=False
        level=self.lod
        if level==4:
            # Read the true terminal rays without emitting their geometry.
            # The two most exposed forks retain a second axis. Aggregate
            # the rest at the original socket with the same seasonal key.
            start,direction,length,radial,thick,fill,tier,tint,paired=args
            self.samples=[]
            self.lod=2
            super().lateral(seed,*args)
            self.lod=4
            shots=self.samples
            self.samples=None
            if shots:
                top=shots[0]
                two=paired and fill>.53
                for i in range(1+int(two)):
                    p=shots[i] if i<len(shots) else top
                    key,root,axis,colour,part,shade,roll=p
                    ray=root-start+axis
                    if not i:
                        ray-=Z*(.056+.161*(1.-tier))
                    weight=1.08 if i else 1.045
                    ray*=weight
                    width=(.335+(length+.11)*.89)*(.855 if two else 1.071)
                    if i:width*=.871
                    self.spray(key,start,ray,width,roll,.13,colour,part,2,shade,12+key%4,leader=not i)
            self.protected=None
            return
        if self.protected and level==3:self.lod=2
        super().lateral(seed,*args)
        self.lod=level
        self.support=None
        self.protected=None

    def pendants(self,seed,*args):
        self.bearing_tip=self.support and seed==self.support[0]
        self.terminal=seed==self.protected
        if self.lod==3:
            # Carry the original terminal and one or both flanks of the
            # paired shoot on the same woody support at middle distance.
            self.squeeze=seed,args[-2],args[0].xy.length>1.16 or args[0].z>12.
            self.lod=2
            super().pendants(seed,*args)
            self.lod=3
            self.squeeze=None
        else:
            super().pendants(seed,*args)
        self.terminal=False

    def span(self,sheet,line,radii,sides,colour):
        if self.samples is not None:return
        if self.support and sheet==self.forks:
            sheet.strand(line,self.support[1],max(2,sides),colour)
            return
        if sheet==self.twig and self.bearing_tip:
            self.bearing_tip=False
            taper=self.support[2]
            if self.support[0]==4977148:
                a,b=line
                line=[a]+[a.lerp(b,t)+V(d) for t,d in LIFT]+[b]
                taper=[taper[0],.00582,.00563,.00543,taper[1]]
            sheet.strand(line,taper,2,colour)
            return
        if sheet==self.twig and self.petiole:
            # Follow the shoulder of the original folded spray.
            sheet.strand(line,[.00517,.00218],2,colour)
            self.petiole=False
            return
        if sheet==self.twig and self.follow is not None:
            # A short petiole inside the folded blade ends 34.6% up the axis.
            line=[line[0]+self.follow,line[1]+self.follow*.654]
        if sheet==self.limbs:
            self.bearing=line
            if self.arm and self.lod<2:
                turns,node,offset,age,count=self.arm
                tangents=[unit(unit(line[min(i+1,5)]-line[max(i-1,0)])+Z*turns[i]) for i in range(6)]
                samples=(2,3,3,3,2) if not self.lod else (1,2,2,2,2)
                internodes.sweep(sheet,line,tangents,radii,samples,sides,colour)
                internodes.renewal(self,line[node],tangents[node],offset,.019,age,count)
                return
            if self.lod==3 and line[0].z<13.7:
                sides=1
        if self.squeeze:
            level=self.lod
            self.lod=3
            radii=[max(r,.0047) for r in radii]
            super().span(sheet,line,radii,0,colour)
            self.lod=level
            return
        if self.protected and self.lod in (1,2):
            if sheet==self.forks or sheet==self.twig and self.terminal:
                sides=max(sides,2)
                floor=.0047 if self.lod==2 else .0034
                radii=[max(r,floor*(1.-.37*i/(len(line)-1))) for i,r in enumerate(radii)]
        super().span(sheet,line,radii,sides,colour)

    def spray(self,seed,root,axis,width,roll,bulge,colour,part,quality,shade,cell,leader=False):
        # Use the same folded atlas and class of wood. A slim, upright young
        # leader bears shorter shoots, warmer and lighter than the old trees.
        size=self.size
        if self.samples is not None:
            if leader:self.samples.append((seed,root,axis,colour,part,shade,roll))
            return
        if self.squeeze:
            parent,strong,edge=self.squeeze
            if strong and edge:
                if seed>parent+106:return
                axis*=1.07
                width*=1.431
            else:
                if not leader and seed!=parent+(53 if (parent//181)%2 else 106):return
                axis*=1.194 if strong else 1.147
                width*=1.913 if strong else 1.679
            quality=2
        if self.lod==4:
            width*={'qy-arch':1.031,'qy-fork':1.031,'qy-bent':1.066,'qy-ridge':1.064,'qy-hollow':1.236,'qy-brink':1.084}[self.name]
            colour*=.984
        weight=smooth(8.1,14.2,root.z)
        tint=V((1.062,1.053,1.012)) if self.bent else V((.982,.991,.962))
        if self.name=='qy-ridge':tint=V((1.008,1.089,.954))
        if self.name=='qy-brink':tint=V((.99,.975,.943))
        tint*=1.+.187*weight
        self.twig.cross=self.lod==1 and seed==5942443
        if self.support and self.support[0]==4977148:
            self.petiole=seed==4977148
            if seed in (4977201,4977254):self.follow=V(LIFT[2][1])
            if seed in (4977307,4977360):self.follow=V(LIFT[0][1])
        local=self.lod<2 and self.name in ('qy-hollow','qy-brink')
        if local:
            # A pair of flattened, more distant neighbours used to line
            # up in profile. Keep the source template on these two.
            if seed==6944246:roll+=.147
            if seed==6941786:roll-=.293
            if seed in SHELTER:width*=SHELTER[seed][0]
        old=len(self.leaves.p)
        super().spray(seed,root,axis*size,width*size,roll,bulge,colour*tint,
                      part,quality,shade,cell,leader)
        if local and seed in SHELTER:
            shelter(self.leaves,old,seed)
            if seed in SHED:
                shed(self.leaves,old,SHED[seed])
                self.panels-=len(SHED[seed])
        if self.petiole:
            # Coarse feathers omit the basal petiole. Extend it just to
            # the first needles while the axis itself is still present.
            self.span(self.twig,[root,root+.244*size*axis],[.00517,.00218],2,self.bark*.918)
        if self.follow is not None:
            for i in range(old,len(self.leaves.p)):
                t=(self.leaves.uv[i][1]*4.-cell//4-.022)/.952
                self.leaves.p[i]=tuple(V(self.leaves.p[i])+self.follow*max(0.,1.-t))
            self.follow=None
        for i in range(old,len(self.leaves.p)):
            n=V(self.leaves.normals[i])
            self.leaves.normals[i]=tuple(unit(n*.823+Z*.407+shade*.133))
            if self.lod==4:
                x,y,z=self.leaves.p[i]
                z-=.742*max(0.,z-17.582)
                self.leaves.p[i]=(x,y,z)
            elif self.flush:
                x,y,z=self.leaves.p[i]
                self.leaves.p[i]=(x,y,min(z,17.718))

def shafts(src):
    names=['主干 · '+k+'-'+str(n) for n in (0,2,3) for k in ('bronze','spire')]
    with bpy.data.libraries.load(str(src),link=False) as (data,pick):
        if not set(names)<=set(data.objects):raise ValueError('Expected the two Grove stems')
        pick.objects=names.copy()
    return dict(zip(names,pick.objects))

def spine(ob):
    """Centres of the unbroken rings before the terminal bud."""
    points=np.array([v.co[:] for v in ob.data.vertices[:35*37]],float).reshape(35,37,3)
    if np.max(abs(points[:,0]-points[:,-1]))>.0001:raise ValueError('Expected closed rings')
    shaft=[]
    for ring in points[:,:36]:
        centre=ring.mean(0)
        radius=np.linalg.norm(ring-centre,axis=1).mean()
        shaft.append(tuple(map(float,centre))+(float(radius),))
    if abs(shaft[-1][2]-17.723)>.001:raise ValueError('Unexpected leader height')
    return shaft

def skin(stem,book,lod,scale,phase):
    """Keep the old base and knots. Remap the mantle in real metres."""
    mesh=stem.data
    sides=(36,36,36,13,8)[lod]
    rings=(35,35,35,12,10)[lod]
    boundary=rings*(sides+1)
    loops=mesh.uv_layers.active.data
    part=mesh.attributes['wl_part'].data
    # The transport sweep already has a duplicated seam and a distance
    # measured from the submerged end. Keep phase stable at the waterline.
    for i in range(boundary):
        part[i].value+=2.
    old=mesh.materials[0]
    if hasattr(book,'west_bark'):
        mesh.materials[0]=book.west_bark
    else:
        cortex(stem,book)
        book.west_bark=mesh.materials[0]
    mesh.materials.append(old)
    for poly in mesh.polygons:
        if min(poly.vertices)>=boundary:
            poly.material_index=1
            continue
        assert max(poly.vertices)<boundary
        for loop in poly.loop_indices:
            j=mesh.loops[loop].vertex_index%(sides+1)
            theta=2.*pi*(j%sides)/sides
            u=(loops[loop].uv.x-.751)*scale+phase
            # Three continuous repeats, with a gentle departure from a
            # straight flute as the stem tapers into the upper branches.
            v=2.88*j/sides
            v+=.041*sin(3.*theta+.487*u)+.012*sin(7.*theta+1.107*u)
            v+=.006*sin(11.*theta-1.416*u)
            loops[loop].uv=(u,v)
    mesh.update()

def build(folder,dest,levels,*,trees=TREES,crown_type=West,filename='WestStand.blend',
          title='曲院 · 檐后杉林'):
    if dest.exists():raise FileExistsError(dest)
    dest.mkdir(parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name=title
    scene.unit_settings.system='METRIC'
    scene['axis']='局部米制。东、北、上。实例在 LotusGrove 中单独缩放与转向。'
    scene['survey']='K1A1566、K1A1575。干线与根颈取自原材，梢长、侧枝留空与色变按实拍推定。'
    scene['edit']='每次只显示一株的一档，保留 wl_asset、wl_part 和原有 UV。'
    scene.world=bpy.data.worlds.new('天空')
    if not scene.world.use_nodes:scene.world.use_nodes=True
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.51,.631,.73,1.)
    scene.world.node_tree.nodes.get('Background').inputs[1].default_value=.62
    rig=collection('00 · 比例与树形')
    sun=bpy.data.lights.new('斜照',type='SUN')
    sun.energy=3.7;sun.angle=.091
    light=bpy.data.objects.new('斜照',sun);rig.objects.link(light)
    light.rotation_euler=(.68,-.759,-.49)
    stems=shafts(folder.parent/'Grove.blend')
    textures=folio(folder)
    for j,(name,(label,stock,salt,scale,angle,pivot,opening)) in enumerate(trees.items()):
        HABITS[name]=(label,salt,scale,angle,pivot)
        STEMS[name]=spine(stems['主干 · '+stock+'-0'])
        OUTWARD[name]=opening
        root=collection(f'{j+1:02} · '+label)
        root['scale']=scale;root['azimuth']=angle;root['pivot']=pivot
        for lod in levels:
            key=f'{name}-{lod}'
            sub=collection(f'L{lod} · '+label,root)
            source=stems[f'主干 · {stock}-{(0,0,0,2,3)[lod]}']
            stem=source.copy()
            stem.data=source.data.copy()
            stem.name='主干 · '+key
            stem.data.name=stem.name
            stem['wl_asset']='botany/'+key
            skin(stem,textures,lod,scale,(.228,.551,1.024,1.467)[j])
            sub.objects.link(stem)
            stem.hide_set(False)
            stem.hide_render=False;stem.hide_viewport=False
            crown=crown_type(name,lod,textures.profiles)
            crown.grow()
            crown.finish(sub,key,textures)
            inactive=lod!=levels[0] or j>0
            layer=bpy.context.view_layer.layer_collection.children[root.name]
            layer.children[sub.name].hide_viewport=inactive
            sub.hide_render=inactive
    scene.camera=camera('主梢与根脚',(0,0,8.5),(0.,-36.,.59),19.42,rig)
    camera('侧影',(0,0,8.5),(36.,0.,.59),19.42,rig)
    camera('侧枝',(0,0,14.),(0.,-22.,-.54),8.37,rig)
    scene.render.resolution_x=820;scene.render.resolution_y=1520
    scene.render.resolution_percentage=100
    scene.render.engine='CYCLES'
    scene.cycles.samples=8;scene.cycles.use_denoising=True;scene.cycles.transparent_max_bounces=41
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_location=(0,0,8.51)
            view.region_3d.view_distance=15.5
            view.region_3d.view_rotation=scene.camera.rotation_euler.to_quaternion()
            view.shading.color_type='MATERIAL';view.shading.show_cavity=True
            view.overlay.show_floor=False;view.overlay.show_extras=False
    # The six reference objects were copied, not linked. Store only local
    # editable geometry, including the copy of each fluted base shape key.
    for source in stems.values():
        data=source.data
        bpy.data.objects.remove(source)
        if not data.users:bpy.data.meshes.remove(data)
    for data in bpy.data.user_map():
        ref=data.library_weak_reference
        if ref and ref.filepath:
            # Wipe the whole fixed-width field before setting a shorter hint.
            ref.filepath='/'*len(ref.filepath.encode())
            ref.filepath='//../Grove.blend'
    clear_browser_history()
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/filename),compress=True,relative_remap=False)

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('redwood',type=Path)
    cli.add_argument('output',type=Path)
    cli.add_argument('--level',type=int,nargs='+',default=list(range(5)),choices=range(5))
    args=cli.parse_args(sys.argv[sys.argv.index('--')+1:])
    build(args.redwood.resolve(),args.output.resolve(),args.level)

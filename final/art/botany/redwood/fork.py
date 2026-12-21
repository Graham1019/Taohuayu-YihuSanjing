"""Two neighbouring dawn redwoods, in local E/N/Z metres.

The first trunk is the original bent form, including the flutes. The lower
part of the second trunk is visible through both the living and winter crowns.
The secondary wood, crown shape and exposure history are inferred.
"""
import argparse
from math import atan2,sin,cos
from mathutils import Quaternion
from pathlib import Path
from random import Random
import sys

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent)]
import stand
import internodes
from sprouts import bezier
from atelier import V,unit,orient,Z,smooth,ip,gold
from habit import stem_at
from arbor import fork_leader

FORK={'qy-fork':('檐后 · 双梢','bronze',17567231,1.014,2.823,(-1724.25,.96382159,-899.75),44.),
      'qy-bent':('檐后 · 向隙','bronze',21836357,1.044,.432,(-1727.5,.65921938,-894.25),-51.)}
CURVE={'qy-fork':(
 (3.4,.75,-.155,.46,.87),(5.2,1.26,-.03,.72,.88),(7.6,1.81,.285,.82,.91),
 (9.4,1.76,.44,.75,.90),(11.,1.53,.48,.73,.86),(12.6,1.27,.63,.72,.86),
 (13.5,1.12,.65,.78,.87),(14.4,.92,.656,.78,.82),(15.2,.793,.58,.77,.82),
 (16.2,.51,.52,.83,.78),(16.9,.35,.357,.88,.76),(17.4,.125,.19,.77,.71)),
 'qy-bent':(
 (3.4,1.09,-.21,.55,.88),(5.2,1.28,-.179,.66,.92),(7.,1.87,.136,.86,.94),
 (8.9,1.99,.341,.92,.91),(10.4,1.72,.562,.89,.92),(12.,1.45,.63,.76,.87),
 (13.2,1.24,.594,.89,.845),(14.2,.943,.663,.78,.79),(15.1,.831,.48,.71,.79),
 (16.,.573,.488,.7,.74),(16.8,.432,.341,.81,.76),(17.4,.134,.243,.78,.722))}

# Slender pairs beside the two live springing branches. Angles in radians
# refer to the bearing twig, independent of the view. The neighbouring
# needles on either side of the raised spur turn in opposite directions.
SPARSE={
    22542997:.411,22543103:-.321,22543050:.326,22543156:-.311,
    22543330:.283,22543436:-.114,22548397:.162,22548437:-.162,22551392:.47,
    22564782:-.448,22564888:.398,22564956:-.168,22564795:.433,
    22564689:.166,22564636:-.169,22564810:-.293,22564941:-.203,
    22570657:-.348,22565168:-.279,22565062:.273,22564835:-.361,22565009:.231,
    22586421:-.39,22510671:.412,22510724:-.327,22510991:.164,
}

# Missing groups of old opposite shoots. The terminal pairs and the
# bearing wood remain. Indices refer to the drawing in sprig.py.
SHED={
    22564782:(4,5,6,17,18,19,24,25,36,37,45,46,47,53,54,59,60),
    22564888:(7,8,14,15,16,21,22,32,33,37,38,45,46,55,56),
    22564835:(3,4,10,11,12),
    22564956:(5,6,7,16,17,22,23,24,36,37,38,43,44,51,52,57,58,59,66,67,68,77,78),
    22565009:(7,8,19,20,21,26,27,36,37,38,47,48,51,52,59,60),
    22565168:(9,10,14,15,16,22,23,30,31,40,41),
    22548437:(12,13,21,22,32,33,46,47,48,59,60,63,64,65),
    22542997:(4,5,12,13,14,26,27,39,40,41,52,53,58,59,60,66,67,71,72,81,82,83),
    22543330:(7,8,9,15,16,22,23,30,31,32,37,38,46,47,55,56,57),
    22543436:(3,4,12,13,24,25,26,34,35,36,46,47,53,54,59,60),
    22570657:(3,4,14,15,16,21,22,30,31,37,38,46,47,55,56),
}

class Neighbours(stand.West):
    unfolded={'qy-bent':SPARSE}
    # Competing secondaries at the tip of the upper south-facing whorl.
    # Preserve both endpoints, carry the paired sockets along each curve.
    # Control handles and the two radii are in local metres.
    elbows={
        22543090:((.057,.006,.103),(-.065,-.018,-.054),.00371,.00186),
        22542944:((.082,-.012,.049),(-.058,.061,.012),.00363,.00174),
        22543171:((.102,-.051,.016),(-.035,.103,-.071),.00543,.00228),
        22586489:((-.058,-.068,.029),(-.008,.092,.039),.00453,.00221),
        22586716:((-.036,-.074,-.016),(.023,.073,.018),.00431,.00191),
        22586262:((-.049,-.059,.012),(.019,.034,-.057),.00311,.00184),
        22586116:((-.051,-.024,-.041),(.061,.014,-.036),.00324,.00191),
        22586570:((-.076,.038,.034),(.077,-.053,-.015),.00486,.00206),
        22564530:((.047,-.061,.021),(.025,.084,-.055),.00332,.00192),
    }
    tips={
        22551165:((.084,-.038,.064),(-.078,-.027,-.014),.00234,.00138),
        22543224:((.069,-.051,.079),(-.027,.047,-.067),.00242,.00114),
        22542997:((.034,-.038,.063),(-.082,.004,-.017),.00194,.00097),
        22545790:((.022,.067,.042),(-.016,-.073,.033),.00191,.00094),
        22548437:((.076,-.053,.032),(-.056,.051,.051),.00206,.00117),
        22545644:((.053,.054,.027),(-.074,-.018,.026),.00183,.00107),
        22543143:((.075,.013,.068),(-.048,-.014,-.072),.00198,.00099),
        22548518:((.031,-.097,-.046),(.026,.035,.089),.00247,.00116),
        22564583:((-.027,-.058,.068),(-.014,.067,-.017),.00191,.00137),
        22586542:((-.008,-.064,-.013),(.051,.031,.036),.00234,.00119),
        22586769:((-.045,-.033,.026),(.025,.043,.001),.00211,.00124),
        22589189:((.008,-.051,-.035),(-.013,.022,.049),.00227,.00115),
        22589270:((-.038,.017,-.029),(.046,.006,.062),.00227,.00112),
    }
    taper=tuple(SPARSE)

    # Thin renewal and a few dry two-pronged spurs at the upper whorls.
    # All daughters spring from the same curved line as the bearing wood.
    trusses={
        22543090:((.30,(-.043,.087,-.042),.007,.124,2),
                  (.62,(.064,-.029,-.053),.016,.741,0)),
        22542944:((.437,(.037,-.029,-.102),.031,.156,1),),
        22551165:((.41,(.089,-.033,-.025),.017,.913,0),),
        22543171:((.631,(.023,-.037,.085),.002,.894,1),),
        22564530:((.384,(.069,-.068,-.111),.016,.454,0),),
        22586489:((.314,(-.079,-.089,.071),.018,.365,2),
                  (.728,(.081,-.071,-.041),.013,.748,0)),
        22586716:((.42,(-.085,-.048,-.097),.021,.035,3),),
        22586262:((.45,(-.026,-.071,-.046),.007,.17,1),),
        22586570:((.493,(-.036,.063,.069),.007,.602,0),),
    }

    def spline(self,sheet,start,end,seed,form):
        a,b,root,tip=form
        steps=9 if not self.lod else 5
        line=[bezier(start,start+V(a),end+V(b),end,k/steps) for k in range(steps+1)]
        radii=[tip+(root-tip)*(1.-k/steps)**.79 for k in range(steps+1)]
        for station,delta,lift,phase,count in self.trusses.get(seed,()):
            socket=ip(line,station)
            parent=unit(ip(line,station+.046)-ip(line,station-.046))
            internodes.renewal(self,socket,parent,delta,lift,phase,count)
        def pigment(t,p):
            # Light reaches the emerging tips; the older base carries a
            # darker bark ring near the lateral pair.
            knee=max(0.,1.-abs(t-.52)*8.)
            return self.bark*V((1.124,1.036,.912))*(.928+.171*t-.162*knee)
        sheet.strand(line,radii,6 if not self.lod else 3,pigment)
        return line

    hanger=False
    def pendant_pair(self,seed,*args):
        self.hanger=seed in (22516689,22516692,22516695) and self.lod<2
        super().pendant_pair(seed,*args)
        self.hanger=False

    tip_axis=False
    leader_base=False

    def pendants(self,seed,*args):
        self.tip_axis=seed==22586315 and self.lod<2
        super().pendants(seed,*args)
        self.tip_axis=False

    def span(self,sheet,line,radii,sides,colour):
        if self.name=='qy-bent' and self.lod<=1 and line[0].z>13.37 and self.samples is None:
            if sheet is self.twig and self.hanger:
                self.hanger=False
                # Carry the two daughter sprays on their original shoulder.
                a,shoulder,b=line[0],line[-2],line[-1]
                early=unit(line[1]-a+Z*.015)
                head=unit((shoulder-a)*.8+(b-shoulder)*.264)
                fall=unit(b-shoulder-Z*.14)
                internodes.sweep(sheet,[a,shoulder,b],[early,head,fall],
                                 [radii[0]*.813,radii[-2]*.801,.00132],
                                 (6,5) if not self.lod else (3,2),6 if not self.lod else 3,colour)
                return
            if sheet is self.twig and self.tip_axis:
                # On this exposed tip the branches meet at the exact
                # sockets used below by the opposite pairs of shoots.
                a,b=line
                nodes=[a,a.lerp(b,.32),a.lerp(b,.692),b]
                sheet.strand(nodes,[.00362,.00304,.00259,.00194],
                             5 if not self.lod else 3,colour,steps=2)
                self.tip_axis=False
                return
            if sheet is self.twig and self.leader_base:
                a,b=line
                p=a.lerp(b,.26)+V((.0003,.0007,.0034))
                q=a.lerp(b,.61)+V((-.0019,.0021,.0048))
                end=a.lerp(b,.917)+V((-.0006,-.0011,.0013))
                sheet.strand([a,p,q,end,b],[.00143,.00131,.00094,.00062,.00038],
                             5 if not self.lod else 3,colour,steps=2,tip=True)
                return
            if sheet is self.limbs and self.lod==0 and len(line)==6:
                # Support the upper sprays on continuous, tapered wood.
                # All the existing whorl sockets are interpolation knots.
                turns=(.144,.062,-.091,.043,.127,-.17)
                directions=[unit(unit(line[min(i+1,5)]-line[max(i-1,0)])+Z*q)
                            for i,q in enumerate(turns)]
                internodes.sweep(sheet,line,directions,radii,(3,3,2,2,2),9,colour)
                return
            if sheet is self.forks and not self.lod and sides>1:
                sheet.strand(line,radii,max(4,sides),colour,steps=2)
                return
        super().span(sheet,line,radii,sides,colour)

    def spray(self,seed,root,axis,width,roll,bulge,colour,part,quality,shade,cell,leader=False):
        close=self.name=='qy-bent' and self.lod<2 and seed in SPARSE
        if close:
            # Taper each exposed spray in proportion to its new length.
            wear=.5+.5*sin(seed*.211)
            axis=axis*(.846+.056*wear)
            width*=.846+.069*wear
            colour=colour*(.947+.069*wear)
            mark=len(self.leaves.p)
        self.leader_base=seed in (22586315,22564583,22551165,22545790,22543143,22586542,
                                  22589189,22586769,22548518)
        super().spray(seed,root,axis,width,roll,bulge,colour,part,quality,shade,cell,leader)
        self.leader_base=False
        if close:
            sheet=self.leaves
            # Compress each little shoot from its rooted end. Keep the
            # opposite leaf rows from curling in the same direction.
            for j in range(mark,len(sheet.p),4):
                a,b,c,d=(V(v) for v in sheet.p[j:j+4])
                bud=(a+b)*.5
                end=(c+d)*.5
                span=end-bud
                s=(j-mark)//4
                angle=.218*sin(s*.742+seed)+.144*cos(1.61*s-seed)
                aft=unit(span-Z*(.041+.114*wear)*span.length)
                if seed in SHED:
                    # At the open side the narrow free tip sags under its
                    # own weight. Keep the root on the axis at all times.
                    droop=.078+.137*sin(s*.394+seed*.73)
                    trim=.962+.124*cos(1.469*s+.43*seed)
                    aft=unit(aft-Z*droop+Z.cross(aft)*(.119*sin(s*.79+seed)))
                    angle+=.281*cos(s*1.39-seed)
                    span*=trim
                pitch=span.rotation_difference(aft)
                turn=Quaternion(aft,angle)@pitch
                foot=Quaternion(aft,.72*angle)@pitch
                bottom=foot@(b-a)*.467
                tip=turn@(d-c)*.444
                apex=bud+aft*(span.length*(.872+.066*wear))
                sheet.p[j:j+4]=[tuple(p) for p in (bud-bottom,bud+bottom,apex-tip,apex+tip)]
                for i,q in enumerate((foot,foot,turn,turn),j):
                    sheet.normals[i]=tuple(q@V(sheet.normals[i]))
            if seed in SHED:
                stand.shed(sheet,mark,SHED[seed])
                self.panels-=len(SHED[seed])

    def slender(self):
        # Assume that a neighbour shades the lower east side. Toward the
        # shoulder of the crown each whorl has its own open side.
        for seed,idx,j,z,a,length,rise,fill in stand.whorls(self.name,FORK,CURVE):
            self.size=stand.profile(self.name,z,CURVE)[-1]
            axis=orient(a)
            crowded=smooth(.063,.961,axis.x+.173*axis.y)
            inside=.79+.21*smooth(7.,12.,z)
            length*=1.-.211*crowded*inside
            if (z<5.7 and idx%4==2) or (7.2<z<15.35 and idx%11==3):
                self.bare+=1
                start,_=self.stem(z)
                tip=start+axis*(.54*length)+Z*(rise-.152)
                elbow=start.lerp(tip,.42)-Z*.098+Z.cross(axis)*.078
                self.span(self.limbs,[start,elbow,tip],[.031,.016,.003],
                          (7,5,3,2,0)[self.lod],self.bark*.94)
                continue
            fill*=1.-.128*crowded
            self.scaffold(seed,idx,j,z,a,length,rise,fill)
        # A less vigorous pair within the upper crown, under the next tier.
        self.size=.624
        self.scaffold(23711953,137,1,15.823,-2.37,.511,.146,.491)
        self.size=.683
        self.scaffold(23719351,138,2,15.26,-.846,.457,.115,.418)
        print('Bent',self.lod,self.scaffolds,self.secondary,self.panels)

    def grow(self):
        if self.name=='qy-bent':
            return self.slender()
        salt=FORK[self.name][2]
        spine,widths=fork_leader(self.stem(5.79)[0])
        side=[tuple(p)+(w,) for p,w in zip(spine,widths)]
        self.limbs.strand(spine,widths,(11,8,5,4,2)[self.lod],self.bark*.887,
                          steps=2 if self.lod<2 else 1,grain=.41 if self.lod<2 else 0.)
        for seed,idx,j,z,a,reach,rise,fill in stand.whorls(self.name,FORK,CURVE):
            self.size=stand.profile(self.name,z,CURVE)[-1]
            ray=orient(a)
            crowded=max(0.,-ray.y-.29*ray.x)*smooth(5.4,9.3,z)
            reach*=1.-.33*crowded
            if crowded>.56 and idx%3==2:fill*=.37
            if z<5.9 and idx%4==0:
                self.bare+=1
                start,_=self.stem(z)
                q=start+ray*(.57*reach)+Z*(rise-.08)
                elbow=start.lerp(q,.6)-.08*Z+Z.cross(ray)*.11
                self.span(self.limbs,[start,elbow,q],[.044,.016,.003],(7,5,3,2,0)[self.lod],self.bark*.92)
                continue
            self.scaffold(seed,idx,j,z,a,reach,rise,fill)
        self.stem=lambda z:stem_at(z,side)
        self.height=17.376
        # Original socket order on the shallow crook, reduced spread towards the trunk.
        for i in range(46):
            rng=Random(133721+341*i)
            t=(i+rng.uniform(.05,.946))/46.
            z=7.068+10.286*t
            a=gold*i+rng.uniform(-.256,.353)
            ray=orient(a)
            # Avoid an opaque seam where the two crowns overlap.
            shade=smooth(-.093,.916,ray.y+.37*ray.x)
            l=ip((.65,1.04,1.71,1.87,1.75,1.824,1.683,1.387,1.117,.723,.132),t)
            length=l*rng.uniform(.778,1.169)*(1.-.355*shade)
            a-=atan2(rng.uniform(-.245,.254),1.)
            rise=length*rng.uniform(.084,.672)
            if (i%4==1 and t<.41) or (ray.y>.65 and i%7==4):
                seed,_=self.stem(z)
                elbow=seed+ray*length*.32+Z*(rise*.33-.08)
                end=seed+ray*length*.47+Z*rise*.53
                self.span(self.limbs,[seed,elbow,end],[.021,.013,.004],(5,4,3,1,0)[self.lod],self.bark*.94)
                continue
            fill=.848*(1.-.27*shade)
            self.size=.89-.142*smooth(.57,.97,t)
            self.scaffold(salt+1875293+i*9179,130+i,i%3,z,a,length*.804,
                          min(17.34-z,rise*(.81+.45*t)),fill)
        print("Fork",self.lod,self.scaffolds,self.secondary,self.panels)

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('redwood',type=Path)
    cli.add_argument('output',type=Path)
    cli.add_argument('--level',type=int,nargs='+',default=list(range(5)),choices=range(5))
    args=cli.parse_args(sys.argv[sys.argv.index('--')+1:])
    stand.build(args.redwood.resolve(),args.output.resolve(),args.level,trees=FORK,
                crown_type=Neighbours,filename='WestFork.blend',title='曲院 · 水上双梢与向隙')

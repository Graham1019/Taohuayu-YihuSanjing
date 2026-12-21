"""Growth from a woody axis to paired, hanging sprays. Blender coordinates."""
from math import pi, sin, cos
from random import Random
from atelier import V, Z, X, Y, unit, smooth, orient, Sheet, ip
import sprouts
import internodes
import leader as apical
from habit import stem_at, branches, HABITS, STEMS, OUTWARD

def twig_axes(axis,roll,normal):
    axis=unit(axis)
    across=unit(axis.cross(normal),axis.orthogonal().normalized())
    face=across.cross(axis)
    across=across*cos(roll)+face*sin(roll)
    return across,across.cross(axis)

# In each template the folded waist lies over the visible rachis and the
# 2% margin is UV padding. Slot zero in texture space is the lower left cell.
CONTOUR=((.42,.022),(.58,.022),(.977,.175),(.937,.628),(.738,.974),
         (.279,.974),(.059,.628),(.023,.175))
TRIM=((.315,.022),(.685,.022),(.976,.352),(.737,.973),(.265,.973),(.024,.352))
PLAIN=((.029,.022),(.971,.022),(.884,.973),(.116,.973))

class Crown:
    unfolded=internodes.OPENED
    taper=()
    elbows={}
    tips={}

    def __init__(self,name,lod,profiles):
        self.name=name
        self.lod=lod
        self.legacy=profiles is None
        self.profiles=profiles
        self.metre=HABITS[name][2]
        self.height=18.70 if name=='qy-lee' else 17.64
        self.limbs=Sheet(32)
        self.forks=Sheet(32)
        self.leaves=Sheet(38)
        self.twig=Sheet(32)
        self.ribbons=Sheet(43,38)
        self.bark=V((.363,.276,.219))
        self.shots=[]
        self.scaffolds=0
        self.secondary=0
        self.sprigs=0
        self.panels=0
        self.sheet_area=0.
        self.stem=lambda z:stem_at(z,STEMS[name])
        self.grafts=[]
        self.bearings={}
        self.spurs={}
        self.open=orient(OUTWARD[name]*pi/180.)

    def foreground(self,point):
        return (not self.legacy and self.lod<=1 and point.z<7.25
                and (point.xy.length>1.77 or point.z<3.28))

    def span(self,sheet,line,radii,sides,colour):
        if not self.legacy and self.lod<3 and (sheet==self.forks or sheet==self.twig):
            # Subpixel support in a distant level. Preserve the centreline
            # and its physical socket. A single narrow strip disappears when
            # viewed edge-on, especially where a tip hangs against the sky.
            end=line[-1]
            outside=smooth(6.32,10.83,end.z)*(.517+.483*smooth(.618,1.862,end.xy.length))
            minimum=(.00274,.00592,.00826)[self.lod]*outside
            if minimum:
                radii=[max(r,minimum*(1.-.22*j/(len(line)-1))) for j,r in enumerate(radii)]
                if self.lod==1 and outside>.819 and sides==1:sides=2
                if self.lod==2 and outside>.733 and sides==0:sides=1
        if sides:
            steps=2 if self.lod==0 and (sheet==self.limbs or sheet==self.forks and line[0].z<6.) else 1
            if not self.legacy and self.lod<=1:
                if sheet==self.limbs and line[0].z<7.11:
                    sides=7
                    steps=2
                if sheet==self.forks and self.foreground(line[-1]):
                    sides=4
                    steps=2
            sheet.strand(line,radii,sides,colour,steps=steps)
        else:
            for a,b,r in zip(line,line[1:],radii):
                across=unit((b-a).cross(Z),X)
                normal=unit(across.cross(b-a))
                i=sheet.v(a-r*across,colour,(0,0),r,normal)
                sheet.v(a+r*across,colour,(0,2*r),r,normal)
                sheet.v(b,colour,((b-a).length,r),r,normal)
                sheet.face(i,i+1,i+2)

    def spray(self,seed,root,axis,width,roll,bulge,colour,part,quality,shade,cell,leader=False):
        self.panels+=1
        extent=axis.length
        self.sheet_area+=width*extent
        layer=self.leaves
        tangent=unit(axis)
        across,normal=twig_axes(tangent,roll,Z)
        if normal.dot(shade)<-.08:
            across=-across
            normal=-normal
        if self.legacy:
            cell=6 if seed%5<2 else 7
        shift=1 if self.legacy else 2
        # Two bend components along the length and an independent cross-fold.
        # Rotation around the axis is botanical, never screen-dependent.
        arch=.61+.285*sin(.41*seed)
        curve=.112*cos(seed*.0127)
        twist=.306*sin(.636*seed)
        fall=.066+.05*cos(.47*seed)
        if not self.legacy:
            plate=self.profiles[cell]
            if self.name=='qy-lee':
                # The sheltered tree has less yellow in the upper branchlets.
                bronze=smooth(11.1,15.6,root.z)
                colour=colour*V((.984,.969-.091*bronze,.987-.052*bronze))
            if self.lod<3:
                dx,dy=plate['size']
                # Only a small subset of shoots is foreshortened at the leader.
                width=.651*width+.349*dx/self.metre
                actual=.731*extent+.269*dy*.952/self.metre
                axis=tangent*actual
                extent=actual
            if self.lod<2 and seed in self.unfolded.get(self.name,()):
                angle=self.unfolded[self.name][seed]
                side=across*cos(angle)+normal*sin(angle)
                up=normal*cos(angle)-across*sin(angle)
                self.panels-=1
                sprouts.unfold(self,seed,cell,root,axis,width,side,up,shade,colour,part)
                return
            if (self.name=='qy-dawn' and (self.lod==0 and seed in sprouts.FULL or
                                          self.lod==1 and seed in sprouts.MIDDLE) or
                    self.name=='qy-lee' and self.lod<2 and seed in sprouts.LEE):
                self.panels-=1
                sprouts.unfold(self,seed,cell,root,axis,width,across,normal,shade,colour,part)
                return
            if not self.foreground(root):
                curve*=.628
                fall*=.561
                bulge*=.78
            profile=tuple(plate['profiles'][quality])
        elif quality==0:
            profile=CONTOUR
        elif quality==1:
            profile=TRIM
        else:
            profile=PLAIN
        def position(u,t,z=0.):
            belly=4.*t*(1.-t)
            dst=root+axis*t+across*((u+curve*belly)*width)
            crease=1. if self.legacy else belly
            dst+=normal*(z+bulge*extent*belly+width*(twist*u*t-fall*u*u*4.*crease))
            return dst
        edge=self.lod<=1 and root.z>6.89 and root.xy.length>1.773
        vulnerable=cell==10 or seed in (237467,254394,269593)
        rim=leader and (self.foreground(root) or edge)
        if leader and root.z>13.6 and self.lod<2:rim=True
        if self.lod==2 and leader and root.z>10.63 and root.xy.length>1.69:rim=True
        if not self.legacy and (rim or vulnerable and self.lod<2):
            # Under a grazing view the first few centimetres of a textured
            # twig fall below a pixel. Keep a short physical petiole through
            # the first row of leaves. It lies on the central fold.
            collar=position(0.,(.448-.022)/.952)
            span=.773 if vulnerable or root.z>8.11 else .654
            thickness=.00302 if vulnerable else .00253
            sides=2 if self.lod==0 or self.foreground(root) or (root.z>14. and self.lod==1) or seed in (237467,254394,269593) else 1
            if self.name=='qy-dawn' and seed in apical.OUTER and self.lod<2:
                apical.bare(self,seed,root,collar)
            elif self.name=='qy-dawn' and seed==151716 and self.lod<2:
                internodes.old_petiole(self,root,root.lerp(collar,span))
            else:
                self.span(self.twig,[root,root.lerp(collar,span)],[thickness,.00157],sides,self.bark*.918)
        start=len(layer.p)
        for s,v in profile+(((.50,.448),) if quality==0 else ()):
            u=s-.5
            t=(v-.022)/.952
            belly=4.*t*(1.-t)
            dst=position(u,t)
            # At either edge a spray turns away from its central vein. Its
            # two sides do not become one bright polygon at glancing angles.
            n=normal+across*(u*.632-twist*t)+tangent*(.46*(2*t-1.)-.183*belly)
            n=unit(n+shade*arch)
            uv=(shift+(cell%4+s)*.25,(cell//4+v)*.25)
            dye=colour*(.93+.084*t+.049*u)
            layer.v(dst,dye,uv,part,n)
        if quality==0:
            for i in range(8):
                layer.face(start+8,start+i,start+(i+1)%8)
        elif quality==1:
            layer.face(start,start+1,start+2,start+5)
            layer.face(start+5,start+2,start+3,start+4)
        else:
            layer.face(start,start+1,start+2,start+3)

    def pendants(self,seed,start,axis,radial,thickness,vigor,shade,energy,strong,tier):
        """Bearing twig with two or three unequal, opposite pairs of short tips."""
        lod=self.lod
        tip=start+axis
        down=unit(axis)
        side=unit(axis.cross(Z),X)
        upper=tier>.78
        scale=.77+.23*vigor
        count=2 if strong else 1
        curve=V((0.,0.,0.))
        bearing=None
        if lod<3:
            self.sprigs+=1
            sides=2 if lod==0 else 1 if lod<=1 else 0
            if self.foreground(tip):sides=3 if strong else 2
            if lod<2 and seed in self.tips:
                bearing=self.spline(self.twig,start,tip,seed,self.tips[seed])
            elif not self.legacy and seed in internodes.ENDS and (
                    self.name=='qy-dawn' or self.name=='qy-lee' and lod<2):
                bearing=internodes.backed_tip(self,seed,start,axis)
            elif self.name=='qy-dawn' and not self.legacy and seed in sprouts.BUDS:
                bearing=sprouts.bud(self,seed,start,axis,thickness)
            elif self.name=='qy-reed' and seed in self.spurs:
                internodes.reed_spur(self,seed,start,tip,thickness)
            elif seed in self.spurs:
                internodes.spur(self,seed,start,tip,thickness,strong)
            elif self.foreground(tip) and strong and not hasattr(self,'detail'):
                curve=Z*(.019+.007*sin(seed))+side*(.016*cos(.12*seed))
                if self.name=='qy-reed' and seed in (569802,570029):
                    internodes.reed_spray_axis(self,seed,start,tip,curve)
                else:
                    self.span(self.twig,[start,start.lerp(tip,.5)+curve,tip],
                              [thickness,thickness*.831,.00127],sides,self.bark*.868)
            else:
                self.span(self.twig,[start,tip],[thickness,.00121],sides,self.bark*.868)
        if lod>=3:
            tip=start
        for i in range(count*2+1):
            finger=Random(seed+i*331+7)
            if lod>=3 and i>=2:continue
            if lod==3 and tier>.995 and i>0:continue
            sign=1 if i%2 else -1
            top=i==0
            if top:
                base=tip
                direct=unit(down+Z*finger.uniform(-.45,.25)+side*finger.uniform(-.39,.34))
            else:
                # A short petiole emerges in pairs and soon turns down.
                base=start.lerp(tip,.692 if i<=2 else .32)+curve*(.616 if i<=2 else .64)
                if bearing:
                    base=ip(bearing,.692 if i<=2 else .32)
                direct=unit(down*finger.uniform(.25,.97)+side*sign*finger.uniform(.47,1.13)
                            +Z*finger.uniform(-1.47,.435))
            if not self.legacy:
                # Hangs increase at the fringe. Retain the leader and a few
                # upward points at the end of young, well-lit shoots.
                weight=1.-.31*smooth(.88,1.,tier)
                drop=weight*(.389+.269*(1.-tier)+.187*sin(.0163*seed+i))
                if tier>.29:
                    drop+=smooth(.29,.71,tier)*(.416+.128*cos(.331*seed+i))
                if .679<direct.z and top:drop*=.52
                if seed+i*53!=128652:
                    direct=unit(direct-Z*drop+side*(.083*sin(.227*seed)))
            span=finger.uniform(.296,.463)*scale
            if upper:span*=1.-.38*smooth(.78,1.,tier)
            if not strong:span*=.87
            if lod==3:
                if self.legacy:
                    span*=1.66 if top else 1.4
                    if top:direct=unit(axis+direct*span)
                else:
                    reach=direct*span+axis*(.811 if top else .441)
                    direct=unit(reach)
                    span=min(span*(1.48 if top else 1.17),max(span*1.11,reach.length))
            spread=span*finger.uniform(.544,.823)
            roll=finger.uniform(-1.22,1.19)+sign*.308
            fold=finger.uniform(.064,.149)
            if not self.legacy:
                # These two boughs have a strong asymmetry measured from
                # below and from the side. All instances share local axes.
                branch=seed+i*53
                if branch==128546:
                    direct=unit(V((.072,.217,-.259)))
                    roll=.173
                if branch==201317:
                    roll=.659
                    direct=unit(direct-.184*Z+.091*side)
                if branch==264394:
                    roll=-.612
                    direct=unit(direct-.591*Z+.26*side)
                if branch==164590:
                    direct=unit(V((.196,.255,-.196)))
                    roll=.724
                if branch==164643:
                    roll=-.456
                if branch==254394:
                    direct=unit(direct-.326*Z+.208*side)
                    roll=.322
                if branch==237467:
                    direct=unit(direct-.38*Z+.178*side)
                    roll=-.754
                if branch==269593:
                    direct=unit(direct-.241*Z-.146*side)
                    roll=.482
                if self.name=='qy-dawn' and lod==0 and seed==146422:
                    if top:
                        direct=unit(V((-.099,-.283,-.067)))
                        roll=-.389
                    if i==1:roll=.342
                    if i==2:roll=-.795
                if tier>.828 and direct.z>.387:
                    direct=unit(direct-.32*Z+side*sign*.279)
            tone=energy*finger.uniform(.87,1.123)
            part=finger.random()
            # Short terminal sprays are clipped to the crown's sole leader.
            limit=(18.818 if self.name=='qy-lee' else 17.758)-base.z
            reach=direct*span
            if reach.z>limit and limit>.01:reach.z=limit
            if reach.length<.046:continue
            quality=lod if lod<2 else 1 if lod==2 and (i==0 or seed%6==0) else 2
            cell=finger.randrange(8)
            if not self.legacy:
                # Siblings never inherit one repeated silhouette.
                variant=seed*173+seed//263+(5 if strong else 7)*i
                cell=(4,5,6,7,8,10)[variant%6] if strong else (0,1,2,3,4,5,6,7,8,10)[variant%10]
                if tier>.832 and i>0:cell=variant%4
                if seed+i*53==128652:cell=2
                if seed+i*53==128546:cell=0
                if lod==3:cell=12+variant%4
                if self.foreground(base) and (i==0 or base.z<3.75 or base.xy.length>2.51):quality=0
                if lod==1 and i>0 and base.z>6.73 and base.xy.length<1.984:quality=2
                if lod==2 and i>0 and base.z>7.43:quality=2
                if lod==2 and i==0 and base.z>6.73 and base.xy.length<1.713:quality=2
                if lod==2 and base.xy.length>2.53 and base.z<7.43:quality=1
            self.spray(seed+i*53,base,reach,spread,roll,fold,tone,part,
                       quality,unit(shade+.316*direct),cell,leader=top)
            if lod==0:
                self.shots.append((base.copy(),reach.copy(),part,seed+i*53,tone.copy()))

    def lateral(self,seed,start,direction,span,radial,thick,fill,tier,weathering,formal):
        """A second-order limb bears upward and downward growth on the same elbow."""
        if self.name=='qy-dawn' and not self.legacy and self.lod<4 and seed in apical.EXTENSIONS:
            direction,span=apical.extend(seed,direction,span)
        self.secondary+=1
        lod=self.lod
        rng=Random(seed)
        side=unit(direction.cross(Z),Y)
        tip=start+direction*span
        mid=start.lerp(tip,.532)+side*span*rng.uniform(-.14,.121)+Z*span*rng.uniform(-.135,.06)
        ray=unit(tip-mid)
        art=V((.986,.944,1.00))*weathering*rng.uniform(.925,1.081)
        shade=unit(.511*radial+.516*direction+Z*.751)
        if lod==4:
            # One distant fork captures the lower trailing growth as well as
            # the tip. Foreground forks instead carry separate woody stems.
            q=direction*(span+.375)
            if q.length<.17:return
            self.spray(seed,start,q,min(.914,.874*q.length+.14),rng.uniform(-1.2,1.23),.12,
                       art,rng.random(),2,shade,rng.randrange(12,16))
            return
        n=(4,2,1,0)[lod]
        if lod==1 and tier>.486 and thick<.014:n=1
        supporting=None
        local=self.name=='qy-dawn' and not self.legacy
        if lod<2 and seed in self.elbows:
            supporting=self.spline(self.forks,start,tip,seed,self.elbows[seed])
            mid=ip(supporting,.51)
        elif seed in internodes.GROWTH and (local and lod<3 or
                self.name=='qy-lee' and not self.legacy and lod<2):
            supporting=internodes.backed_arc(self,seed,start,tip,thick)
            mid=ip(supporting,.51)
        elif self.name=='qy-reed' and not self.legacy and lod<2 and seed in (569749,569976):
            internodes.reed_fork(self,seed,start,mid,tip,thick)
        elif local and lod<2 and seed in internodes.LATERALS:
            internodes.lateral(self,seed,start,mid,tip,radial,thick,formal and fill>.53)
        elif local and lod<3 and seed in internodes.FORKS:
            supporting=internodes.flank(self,seed,start,mid,tip,thick)
            mid=ip(supporting,.51)
        elif local and lod<3 and seed in sprouts.ELBOWS:
            supporting=sprouts.elbow(self,seed,start,mid,tip,thick)
            mid=ip(supporting,.505)
        elif local and seed in sprouts.OLDER:
            supporting=sprouts.fork(self,seed,start,tip,thick)
            tip=supporting[-1]
            mid=ip(supporting,.507)
            ray=unit(tip-ip(supporting,.822))
        else:
            self.span(self.forks,[start,mid,tip],[thick,.57*thick,.0021],n,self.bark*.912)
        count=(4 if formal else 3) if fill>.53 else 2
        if tier>.886:count=2
        for k in range(count):
            gen=Random(seed+k*317+139)
            if k==0:
                mode=unit(ray+side*gen.uniform(-.43,.55)+Z*gen.uniform(-.477,.64))
                source=tip
            else:
                source=mid if k in (1,2) else mid.lerp(tip,.624)
                if supporting:
                    nodes=(0.,.407,.655,.829) if seed in sprouts.OLDER else (0.,.508,.514,.824)
                    source=ip(supporting,nodes[k])
                # Terminal ends may be pendant but not twisted back through the fork.
                uplift=gen.uniform(-1.34,.292) if k<3 else gen.uniform(.332,1.142)
                mode=unit(ray*gen.uniform(.416,.799)+side*(-1 if k%2 else 1)*.861+Z*uplift)
            stretch=(.176+span*.179)*gen.uniform(.78,1.14)
            stretch*=1.-.61*smooth(.826,1.,tier)
            if not self.legacy and tier>.287:
                # The upper bough lifts, its short lateral twigs bow in
                # hanging groups. Their inclination is independent of the
                # angle of the stouter preceding branch.
                d=smooth(.287,.618,tier)
                strength=.126 if k==0 else .551
                mode=unit(mode-Z*strength*d*(.876+.316*sin(1.337*seed+k)))
                stretch*=1.+d*(.223 if k else .132)
            tone=art*gen.uniform(.891,1.061)*(.97+.103*mode.z)
            self.pendants(seed+k*2647+53,source,mode*stretch,radial,min(.0051,thick*.463),
                          fill,shade,tone,k==0 or (formal and k==1),tier)

    def pendant_pair(self,seed,base,radial,side,reach,tier,tint):
        """Two ranks of short shoots on a slender arching side branch."""
        rng=Random(seed+784303)
        swing=rng.uniform(-.75,.75)
        extent=(.276+.132*reach)*rng.uniform(.90,1.31)
        extent*=1.-.54*smooth(.842,1.,tier)
        dip=extent*rng.uniform(.681,1.329)
        axis=unit(radial+side*swing)
        elbow=base+axis*extent*.318+Z*.026
        shoulder=base+axis*extent*.646-Z*dip*.294
        tip=base+axis*extent*.755-Z*dip
        tint=V((.98,.966,1.))*tint*rng.uniform(.928,1.093)
        light=unit(.69*radial+.781*Z+side*.13)
        if self.lod==4:return
        if self.lod==3:
            delta=tip-base-Z*.224
            self.spray(seed,base,delta,min(.423,.442*extent+.121),swing,.137,
                       tint,rng.random(),2,light,12+seed%4)
            return
        r=.0047+.0011*reach
        bearing=None
        if self.name=='qy-lee' and seed==1923748 and self.lod<2:
            bearing=internodes.pendant(self,base,tip)
            tip=bearing[-1]
        elif self.name=='qy-dawn' and not self.legacy and self.lod<2 and seed in internodes.HANGERS:
            if seed==237257:internodes.pendent_leader(self,base,elbow,shoulder,tip,r)
            else:internodes.hanger(self,base,elbow,shoulder,tip,r)
        elif self.lod==0:
            self.span(self.twig,[base,elbow,shoulder,tip],[r,r*.814,r*.572,.00137],3,self.bark*.929)
        else:
            self.span(self.twig,[base,shoulder,tip],[r,r*.572,.00137],1,self.bark*.929)
        for j,sign in enumerate((0,-1,1)):
            start=tip if not sign else shoulder
            if bearing and sign:start=ip(bearing,.531 if sign<0 else .684)
            pitch=unit(axis*rng.uniform(.116,.347)+side*sign*rng.uniform(.44,.897)
                       -Z*(.813+.229*sin(seed-.869*j)))
            span=(extent*.43+.128)*rng.uniform(.857,1.281)
            blade=span*rng.uniform(.389,.628)
            self.spray(seed+j,start,pitch*span,blade,swing+sign*.67,.131,tint,
                       rng.random(),(0,1,2)[self.lod],light,(seed+3*j)%8,leader=j==0)

    def scaffold(self,seed,idx,j,elevation,azimuth,reach,rise,fill):
        lod=self.lod
        rng=Random(seed)
        self.scaffolds+=1
        tier=smooth(3.2,18.81 if self.name=='qy-lee' else 17.75,elevation)
        start,bole=self.stem(elevation)
        radial=orient(azimuth)
        side=Z.cross(radial)
        # Stocky collar, a changing elbow, then slender interrupted pairs.
        width=min(.436*bole,(.017+.016*reach)*rng.uniform(.756,1.091))
        end=start+reach*radial+rise*Z
        bend=rng.uniform(-.174,.176)*reach
        curvature=rng.uniform(-.173,.037)*reach
        a=start.lerp(end,.147)+side*.43*bend+Z*(.042*reach)
        b=start.lerp(end,.343)+side*.74*bend+Z*(.056*reach+.74*curvature)
        c=start.lerp(end,.594)+side*bend+Z*curvature
        d=start.lerp(end,.826)+side*bend*.31+Z*(.813*curvature)
        outer=max(0.,radial.dot(self.open))
        if not self.legacy and elevation>6.:
            # A long springing upper limb has an uneven elbow. The extension
            # rises off the stem, arches and dips at the less rigid tip.
            tension=smooth(6.,11.,elevation)*(1.-.73*smooth(13.5,17.,elevation))
            flex=tension*(.138+.048*reach)*(.81+.259*cos(.61*seed))
            a+=Z*flex*.307
            b+=Z*flex*.739
            c+=Z*flex
            d+=Z*flex*.579
            end-=Z*flex*.317
            width*=1.-.093*tension
        line=[start,a,b,c,d,end]
        if end.z>self.height:end.z=self.height
        if lod==4:
            line=[start,b,c,d,end]
            self.span(self.limbs,line,[width*k for k in (1.,.788,.531,.283,.132)],0,self.bark)
        else:
            n=(8,5,3,2)[lod]
            if self.name=='qy-lee' and seed in internodes.SHELTERED and not self.legacy and lod<2:
                a,b,c,d=internodes.shelter(self,seed,line,width)
            elif self.name=='qy-dawn' and not self.legacy and lod<2 and seed in internodes.APICAL:
                internodes.crown_axis(self,seed,line,width)
            elif self.name=='qy-dawn' and not self.legacy and lod<2 and seed in internodes.SHORE:
                internodes.bearer(self,seed,line,width)
            elif self.name=='qy-dawn' and seed==119741 and not self.legacy and lod<3:
                self.span(self.limbs,line,[width*k for k in (1.23,.932,.744,.501,.292,.153)],n,self.bark)
            elif self.name=='qy-dawn' and seed in internodes.LIMBS and not self.legacy and lod<3:
                a,b,c=internodes.growth(self,seed,line,width)
            elif self.name=='qy-dawn' and seed==128752 and not self.legacy and lod<3:
                from junctions import live_axis
                live_axis(self,line,[width*k for k in (1.23,.932,.744,.501,.292,.123)])
                a,b=line[1:3]
            elif self.name=='qy-dawn' and seed==137763 and not self.legacy:
                self.span(self.limbs,line,[width*k for k in (1.168,.882,.706,.456,.244,.147)],n,
                          self.bark*V((1.091,1.035,.978)))
            else:
                self.span(self.limbs,line,[width*k for k in (1.23,.932,.744,.501,.292,.123)],n,self.bark)
        tint=(.878-.124*smooth(.214,.784,tier))*rng.uniform(.876,1.091)
        if not self.legacy:
            tint*=1.+(.173*outer+.063)*(1.-.62*smooth(.49,.91,tier))
            if self.name=='qy-flare':tint*=1.057+.131*smooth(.154,.696,tier)
            if elevation>6.8:
                # Preserve sun gaps between successive runs of hanging
                # growth and retain the habitable middle of the crown.
                full=(self.name=='qy-reed' and tier>.61) or (self.name=='qy-flare' and tier>.83)
                if self.name=='qy-lee' and elevation>14.45:full=True
                if j==0 or full or (tier>.431 and cos(seed*.47)>.1):
                    self.pendant_pair(seed+373,end,radial,side,reach,tier,tint)
                if tier>.23 and (full or j==0 or outer>.62):
                    self.pendant_pair(seed+376,c,radial,side,reach,tier,tint)
                if (tier>.46 and tier<.9 or full) and j==0:
                    self.pendant_pair(seed+379,b,radial,side,reach,tier,tint*.97)
        # Release the central bole up high. The lower boughs carry a
        # second trailing pair close to the branch collar.
        ext=(reach*reach+rise*rise)**.5
        for m,origin in enumerate((end,d,c,b,a)):
            if m==4 and (tier>.52 or j>=2):continue
            if m==3 and tier>.79:continue
            if m>=2 and tier>.925:continue
            if m>=1 and tier>.99:continue
            for sign in (1,-1):
                f=seed+m*227+sign*73+26701
                pick=Random(f)
                gain=0. if self.name=='qy-dawn' else .169*smooth(.37,.744,tier)
                if (m>0 or sign<0) and pick.random()>.95*fill+.041+gain:continue
                w=pick.uniform(.716,1.15)
                spread=w*(.73 if m>0 else .31)
                drift=pick.uniform(-.491,.477)+.36*tier
                if m==0:drift+=.182
                if m>=3:drift-=.433
                mode=unit(radial*pick.uniform(.413,.98)+side*spread*sign+Z*drift)
                length=(.13+ext*pick.uniform(.197,.311))*(.795 if m==0 else 1.)
                length*=1.-.61*smooth(.85,1.,tier)
                if lod==4 and m==4:continue
                thick=width*(.206 if m==0 else .363)
                if self.name=='qy-dawn' and seed in internodes.LIMBS and not self.legacy and lod<3:
                    thick=internodes.load(seed,m,thick)
                if self.name=='qy-dawn' and f==146515 and not self.legacy and lod<3:
                    thick*=.473
                args=(f,origin,mode,length,radial,max(.0025,thick),fill,tier,
                      tint*(1.-m*.041),m==1 or m==2)
                if self.name=='qy-dawn' and not self.legacy and idx==0 and j==0 and (m==0 or (m==1 and sign==1)):
                    self.grafts.append(args)
                else:
                    self.lateral(*args)

    def grow(self,one=False):
        for args in branches(self.name):
            if one and args[1:3]!=(1,0):continue
            self.scaffold(*args)
        if self.name=='qy-dawn' and not one and not self.legacy and self.lod<3:
            apical.tip(self)
        print('Organs',self.name,self.lod, self.scaffolds,self.secondary,self.sprigs,
              self.panels,round(self.sheet_area,1),flush=True)

    def finish(self,group,key,materials):
        for label,sheet in [('侧枝',self.limbs),('复枝',self.forks),('小枝',self.twig),
                            ('枝端屈折面',self.leaves),('羽枝单叶',self.ribbons)]:
            o=sheet.finish(label+' · '+key,group,key,materials)
            if o:
                o['habit']='Metasequoia growth study. Inspect +Z leader and paired short shoots.'

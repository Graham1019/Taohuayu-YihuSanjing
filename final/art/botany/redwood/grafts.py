"""The lake-facing fork of the oldest tree, in the unmodified tree frame.

Four branch-distance levels share the same parent junctions. Levels 0 and 1
keep every leaf in the same socket. Level 2 retains the actual bending axes
and projects one feather per rachis. Level 3 uses its two end sections.
"""
from math import sin, cos, pi
from random import Random
from atelier import V, X, Y, Z, Sheet, ip, smooth, unit
from lamina import Crown, twig_axes
from sprig import axis as axis_at

def lean_across(tangent,normal,roll=0.):
    """An adaxial surface turns gently, independently of the observer."""
    across=unit(tangent.cross(normal),tangent.orthogonal().normalized())
    up=across.cross(tangent)
    across=across*cos(roll)+up*sin(roll)
    return across,across.cross(tangent)

def curve(root,direction,metres,offset,fall,side,scale,steps,neck=None):
    """Integrate an inextensible shoot with more droop near the free end."""
    pts=[root]
    for i in range(steps):
        t=(i+.5)/steps
        axis=direction+side*offset*(1.-2.*t)+Z*fall*(.367-t**1.52)
        if neck is not None:
            axis=unit(neck).lerp(unit(axis),smooth(0.,.272,t))
        pts.append(pts[-1]+unit(axis)*metres/(scale*steps))
    return pts

def bezier(arc,t):
    a,b,c,d=arc
    h=1.-t
    return a*(h**3)+b*(3.*h*h*t)+c*(3.*h*t*t)+d*(t**3)


# The keys name the bearing twig, node and side. Stations follow the
# short shoot from the axis to its tip. Each pair shares a station.
# Only the exposed short shoots at the lakeside fork use this F0 profile.
# The columns are station, width factor, forward deflection,
# twist (radians) and extra arch as a fraction of the blade length.
NEAR_PAIRS={
    (128652,1,1):((0.,.89,.041,-.059,.012),(.29,1.,-.052,.212,-.033),
                (.48,.873,.069,-.071,.025),(.614,.806,.024,.324,.033),
                (.73,.953,-.074,.041,-.025),(.85,.849,-.022,-.171,.009),
                (1.,.747,.085,.092,.023)),
    (128652,2,1):((0.,.881,-.013,.209,-.014),(.34,.976,.032,-.185,.027),
                (.54,.846,-.071,.173,-.018),(.78,.937,-.017,-.102,.018),
                (1.,.838,.073,.179,.024)),
    (128652,3,1):((0.,.935,.02,-.048,-.019),(.39,.856,.088,.179,.03),
                (.628,1.021,-.046,-.099,-.011),(.81,.908,.042,-.239,.016),
                (1.,.851,.065,-.114,.023)),
    (128652,4,1):((0.,.86,.052,-.153,.021),(.373,.931,-.008,.207,-.017),
                (.549,.979,-.059,.098,.028),(.721,.883,.075,-.153,-.018),
                (1.,.815,.103,-.047,.018)),
    (128599,2,1):((0.,.912,-.02,.161,-.011),(.265,1.,.051,.319,.034),
                (.48,.923,-.066,.136,.026),(.65,.971,-.033,-.156,-.013),
                (.80,.869,.069,.25,.025),(1.,.831,.103,.086,.016)),
    (128652,1,-1):((0.,.947,-.031,.072,.018),(.242,1.027,.067,-.173,-.014),
                   (.414,.976,.015,.215,.011),(.637,1.039,-.086,-.093,.033),
                   (.814,.916,.067,.296,-.018),(1.,.905,.077,.117,.019)),
    (128652,2,-1):((0.,1.016,.018,-.165,-.007),(.253,.954,-.073,.139,.024),
                   (.45,1.035,.063,-.043,.034),(.69,.918,.017,.259,-.023),
                   (1.,.976,.071,.412,.013)),
    (128652,4,-1):((0.,.934,.057,-.129,.026),(.337,1.048,.019,.197,-.014),
                   (.534,.953,-.063,.047,.032),(.716,1.04,.043,-.169,.009),
                   (1.,.958,.062,.183,-.021)),
    (128652,5,1):((0.,1.041,-.023,-.115,-.018),(.249,.931,.077,.159,.014),
                  (.402,1.032,-.052,.011,.027),(.628,.981,.086,-.264,-.022),
                  (.823,1.026,-.014,.249,.018),(1.,.926,.051,.033,.03)),
    (128652,6,1):((0.,1.038,.021,.124,.021),(.34,.936,-.065,-.103,-.013),
                  (.55,1.024,.074,.243,.025),(.75,1.018,-.033,-.176,.011),
                  (1.,.959,.081,.136,-.021)),
    (128546,0,-1):((0.,1.024,-.021,-.147,.017),(.206,1.053,.085,.014,-.015),
                   (.483,.956,-.064,.23,.024),(.713,1.073,.029,-.124,-.018),
                   (1.,.921,.085,.297,.012)),
    (128546,1,-1):((0.,.921,.054,.109,.026),(.306,.998,-.062,-.048,-.017),
                   (.54,.97,.083,.239,.032),(.765,.909,-.043,.084,-.011),
                   (1.,.987,.089,.382,.023)),
    (128546,2,-1):((0.,.968,.068,.126,-.019),(.268,1.015,-.041,.334,.029),
                   (.523,.927,.062,.063,.012),(.711,1.019,-.054,.376,-.014),
                   (1.,.981,.034,.253,.016)),
    (128599,2,-1):((0.,1.055,-.024,-.277,.019),(.324,.973,.065,-.113,-.016),
                   (.572,1.04,-.055,-.246,.024),(.714,.991,-.016,.068,-.007),
                   (1.,.966,.075,-.113,.013)),
    (128599,1,1):((0.,1.016,.063,-.204,-.011),(.296,.948,-.043,-.089,.035),
                  (.523,.981,.072,-.251,.012),(.719,1.011,-.066,.126,-.011),
                  (1.,.942,.066,-.187,.01)),
}

def needle_pose(rows,t,side,age):
    """Adjacent pairs develop together. One side rolls a little farther."""
    for a,b in zip(rows,rows[1:]):
        if t<=b[0]:
            v=smooth(a[0],b[0],t)
            width,forward,turn,bow=(u+(w-u)*v for u,w in zip(a[1:],b[1:]))
            # The lower rank loses a little width as it curls.
            width*=1.-side*forward*.46-.043*age
            forward+=side*(bow-.016)
            turn+=side*(.046+forward*.583)+age*.123
            return width,forward,turn,bow

def supple_shape(direction,across,up,sign,length,width,bend,weather,roll,profile):
    """Change the arch and the shoulder, retaining the basal edge and chord."""
    breadth,forward,turn,bow=profile
    hook=.071+sign*.082*sin(5.117*bend)+weather*.076
    fall=-bend*.413
    arch=.061+.043*cos(6.19*bend)+bow
    lift=-.83*bow+sign*forward*.424
    # Rotation of the free end preserves the end-to-end length.
    end=(1.+hook*hook+fall*fall-(hook+forward)**2-(fall+lift)**2)**.5
    shoulder=.323+.792*forward+.121*turn
    waist=.807-.448*forward+.084*turn

    # Use the ratio of width to length to shape the blunt tip.
    # One margin opens before the other as the leaf turns off the stem.
    radius=max(.061,min(.156,width*breadth*.596/length))
    throat=.115+.24*forward-.094*turn
    fullness=.915+.27*turn-1.174*bow
    skew=.52*turn-.302*roll+.76*forward
    def sample(t,u,ridge):
        mark=t
        if mark==.118:t=throat+.046*u
        elif mark==.34:t=shoulder+.073*u*skew
        elif mark==.614:t=.594+.223*forward-.092*turn+.059*u*skew
        elif mark==.835:t=waist+.124*u*skew
        elif mark==.963:t=1.-radius*(.477+.437*turn+.673*u*skew)
        elif mark==.992:t=1.-radius*(.118+.17*turn+.437*u*skew)
        v=smooth(.02,.909,t)
        angle=turn*(.492*smooth(.014,.392,t)+.508*v)
        wing=across*cos(angle)+up*sin(angle)
        face=up*cos(angle)-across*sin(angle)
        curl=hook+forward
        sag=fall+lift
        width_at=breadth*(1.+(.043*turn+bow)*u)
        width_at*=1.-(.071+.54*forward)*v
        if mark==.118:width_at*=1.+.371*turn-.97*bow
        elif mark==.614:width_at*=1.011-.233*turn+.9*bow
        elif mark==.835:width_at*=fullness
        elif mark>.835:width_at*=.77+.23*fullness
        relief=.099+bow*.387 if ridge else -.117*abs(u)
        x=length*t*(1.+(end-1.)*t)
        y=length*t*(curl*t+forward*.732*(1.-t))
        z=length*t*(arch*4.*(1.-t)+sag*t)
        if mark==.118:
            # A very short decurrent neck remains seated on the axis.
            y-=width*.071
            z-=width*(.056+.049*u)
        pos=direction*x+across*y+up*z
        pos+=wing*(width*u*width_at)+face*width*(relief+u*roll*t)
        slope=(4.*arch*(1.-2.*t)+2.*sag*t)*cos(angle)
        slope-=(2.*curl*t+forward*.732*(1.-2.*t))*sin(angle)
        normal=unit(face+wing*(u*.544-roll*t)-direction*slope)
        return pos,normal
    return sample


class Graft(Crown):
    def __init__(self,tree,detail):
        super().__init__(tree.name,0,tree.profiles)
        self.detail=detail
        self.count=0
        self.ranks=0
        self.wood=0
        self.macro=None
        self.hand=None
        for branch in tree.grafts:
            self.lateral(*branch)
        # The fragment material uses the fractional radius for moss and
        # reads the young-twig band separately from mature fluted bark.
        for sheet in (self.limbs,self.forks,self.twig):
            sheet.part=[3.+value for value in sheet.part]
        assert self.secondary==3 and self.wood==38
        print('FORK',self.detail,'sprays',self.wood,'rachises',self.ranks,
              'leaves',self.count,'panels',self.panels,flush=True)

    def pendants(self,seed,start,axis,radial,thickness,vigor,shade,energy,strong,tier):
        # A petiole pair is rooted in a particular node of the carrying twig.
        right=unit(axis.cross(Z),Y)
        bend=Z*(.018+.013*cos(.831*seed))+right*(.021*sin(.323*seed))
        self.path=[start+axis*t+bend*(4.*t*(1.-t)) for t in (0.,.32,.692,1.)]
        self.finger=seed
        super().pendants(seed,start,axis,radial,thickness,vigor,shade,energy,strong,tier)

    def sweep(self,sheet,path,radii,sides,colour,identity,steps=1,opening=None):
        """Bark ridges on a continuous tube, including the terminal elbow."""
        from math import tau
        from atelier import resample
        if sides<3:
            sheet.strand(path,radii,sides,colour)
            return
        points=resample(path,steps)
        radii=resample(radii,steps)
        old=None
        u=None
        arc=0.
        phase=sin(identity*1.363)
        for k,(p,r) in enumerate(zip(points,radii)):
            before=points[max(0,k-1)]
            after=points[min(len(points)-1,k+1)]
            arc+=(p-before).length
            tangent=unit(after-before)
            if u is None:
                u=unit(tangent.cross(Y if abs(tangent.z)>.89 else Z))
            else:
                u=unit(u-u.dot(tangent)*tangent,tangent.orthogonal())
            if opening and opening[0]<k<opening[1]:
                old=None
                continue
            v=tangent.cross(u)
            slope=(radii[max(k-1,0)]-radii[min(k+1,len(points)-1)])/max(.001,(after-before).length)
            row=[]
            for j in range(sides+1):
                a=tau*(j%sides)/sides
                radial=u*cos(a)+v*sin(a)
                pleat=.047*cos(2.*a+phase+.719*arc)+.039*sin(3*a+phase-4.28*arc)
                seam=.032*sin(5*a+7.1*arc)+.029*cos(11.*a+5.*arc)
                radius=r*(1.+pleat+seam)
                tint=colour*(.97+pleat+seam+.079*sin(24.6*arc+phase)+.061*cos(61.3*arc))
                if sheet==self.twig:
                    blush=.51+.38*cos(34.62*arc+1.011*phase)+.11*sin(a+23.31*arc)
                    tint*=V((1.012+.124*blush,1.-.116*blush,.938-.128*blush))
                n=unit(radial+tangent*slope+.084*sin(3.*a+6.*arc)*tangent.cross(radial))
                row.append(sheet.v(p+radial*radius,tint,(arc,j*tau*radii[0]/sides),identity,n))
                if j and old is not None:
                    sheet.face(old[j-1],old[j],row[j],row[j-1])
            if opening and k in opening:self.cuffs.append(row)
            old=row
        # Small woody bud at the branch end. The end disc has its own UV.
        p=points[-1]
        for j in range(sides):
            def cap(k):
                angle=k*tau/sides
                return sheet.v(sheet.p[old[k]],colour*.966,(.5+.5*cos(angle),.5+.5*sin(angle)),identity,tangent)
            a,b=cap(j),cap(j+1)
            c=sheet.v(p+tangent*radii[-1]*.615,colour*1.149,(.5,.5),identity,tangent)
            sheet.face(a,b,c)

    def span(self,sheet,line,radii,sides,colour):
        if sheet is self.twig:
            # Defer these rings. The continuation and the supporting wood
            # share a single sweep, with no cap or seam at the elbow.
            self.stalk=(radii[0],colour)
        else:
            radii=[r*1.232 for r in radii]
            self.sweep(sheet,line,radii,(9,7,5,3)[self.detail],colour,radii[1],
                       steps=5 if self.detail<2 else 1)

    def carrier(self,points,radii,tint,i):
        if self.detail==3:
            # At this scale short axes are a few pixels long. Retain their
            # actual sockets rather than collapsing them into a larger fan.
            if i==0:
                r0,pigment=self.stalk
                stem=self.path[:]
                if self.finger==128546:
                    stem[2]=bezier(self.bow,.46)
                    stem[-1]=points[0]
                self.twig.strand(stem,[r0,r0*.87,r0*.59,.00163],2,pigment)
            self.twig.strand(points,radii,1,tint)
            return
        # Open only the shoulder of the close fork, leaving all leaf sockets intact.
        collar=self.detail==0 and self.finger==128546 and i<=2
        if i==0:
            if collar:self.cuffs=[]
            r0,pigment=self.stalk
            # Irregular paired nodes carry the two laterals. The stem swells
            # before a fork and narrows again where the side shoot departs.
            path=[self.path[0]]
            widths=[r0*1.119]
            for j in (1,2):
                point=self.path[j]
                w=r0*(.877 if j==1 else .643)
                swell=.123*sin(self.finger*1.13+j*2.31)
                joint=self.finger==128546 and j==2
                # A live pair has already replaced the bud on this node.
                # Roll through the shoulder with the same tangent on either
                # side of the socket shared by its two daughter shoots.
                before=self.path[j-1].lerp(point,.866)
                after=point.lerp(self.path[j+1],.125)
                if self.finger==128546 and j==1:
                    after=bezier(self.bow,.061)
                if joint:
                    point=bezier(self.bow,.46)
                    before=bezier(self.bow,.399)
                    after=bezier(self.bow,.508)
                    if self.detail<=1:
                        path.append(bezier(self.bow,.228))
                        widths.append(r0*.77)
                if self.detail<=1:
                    path.append(before)
                    widths.append(w*(1.086 if joint else 1.037+swell*.47))
                path.append(point)
                widths.append(w*(1.131 if joint else 1.296+swell))
                if self.detail<=1:
                    path.append(after)
                    widths.append(w*(.896 if joint else .933))
                    # A short dormant bud and the scar of the opposite shoot
                    # sit obliquely in the shoulder of selected young forks.
                    if not joint and (j+self.finger)%3!=0:
                        forward=unit(self.path[j+1]-self.path[j-1])
                        right,up=lean_across(forward,Z,.871*self.finger+.627*j)
                        radial=unit(right+up*.45*(-1 if j==1 else 1))
                        A=point+radial*w*.61-forward*w*.64
                        B=point+radial*w*1.17
                        C=point+radial*w*1.56+forward*w*(1.31+.743*swell)
                        D=C+forward*w*.38+radial*w*.12
                        self.sweep(self.twig,[A,B,C,D],[.757*w,.646*w,.378*w,.219*w],
                                   6 if self.detail==0 else 4,pigment*V((1.21,1.106,.903)),w*.62)
            if self.finger==128546 and self.detail<2:
                # The young continuation narrows where last year's wood
                # changes colour beside the final pair of laterals.
                path.append(bezier(self.bow,.553))
                widths.append(r0*.394)
            path.extend(points)
            if self.finger==128546:
                radii=[r*(.778+.188*j/(len(radii)-1)) for j,r in enumerate(radii)]
                radii[0]=max(r0*.341,radii[0]*1.076)
            else:
                radii[0]=max(r0*.417,radii[0]*1.112)
            widths.extend(radii)
            self.sweep(self.twig,path,widths,(9,6,4)[self.detail],pigment,r0*.792,
                       3 if self.detail==0 else 2 if self.detail==1 else 1,
                       opening=(16,26) if collar else None)
        else:
            r=radii[0]
            if self.detail<2:
                # Asymmetric branch collar. Its first ring lies inside the
                # parent, including during the largest programmed bend.
                p=points[0]
                path=[p,p.lerp(points[1],.137),p.lerp(points[1],.361)]+points[1:]
                widths=[r*1.19,r*1.111,r*.921]+radii[1:]
                if self.finger==128546 and i in (1,2):
                    path[1]=bezier(self.fork,.064)
                    path[2]=bezier(self.fork,.177)
                    widths[:3]=[r*1.227,r*1.152,r*.957]
            else:
                path=points
                widths=radii
            self.sweep(self.twig,path,widths,(6,4,3)[self.detail],tint,r*.721,
                       2 if self.detail==0 else 1,opening=(-1,6) if collar else None)
            if collar and i==2:
                from shoulder import shoulder
                shoulder(self.twig,self.cuffs)

    def spray(self,seed,root,axis,width,roll,bulge,colour,part,quality,shade,cell,leader=False):
        i=(seed-self.finger)//53
        root=self.path[-1 if i==0 else 2 if i<=2 else 1]
        rng=Random(2042+seed*37)
        self.wood+=1
        main=unit(axis)
        # Some lateral buds join the long shoot standing out from its plane.
        # The exposed outer tips droop under their own weight.
        direct=unit(main+Z*rng.uniform(-.191,.105))
        active=self.finger in (128546,128773)
        self.full_rib=active and self.detail==0
        self.by_rachis=self.finger in (131420,134067,136714)
        desired=min(.448,max(.244,.082+.556*axis.length*self.metre))
        if seed==128546:
            desired=.354
            roll=.394
            direct=unit(V((.054,.149,-.26)))
        if seed==128652:
            desired=.419
            roll=-.811
        if seed==128705:
            direct=unit(direct+X*.284-Y*.223)
            roll=1.016
        if seed==128758:
            direct=unit(direct-Y*.517+Z*.16)
        if seed==128599:
            # The older side shoot departs below the young central axis.
            # In its first state the lateral and the extension appeared as
            # one almost horizontal rod when viewed from the landing.
            direct=unit(direct+X*.061-Z*.237)
        right,face=twig_axes(direct,roll,Z)
        count=max(6,round(desired/rng.uniform(.037,.046)))
        neck=unit(self.path[-1]-self.path[-2])
        if i:
            q=2 if i<=2 else 1
            parent=unit(self.path[q+1]-self.path[q-1])
            neck=unit(direct*.836+parent*.421)
        raw=curve(root,direct,desired,rng.uniform(-.331,.349),
                  rng.uniform(.39,.92),right,self.metre,count+1,neck)
        knots=[root]
        layout=Random(seed*491)
        for node in range(1,count+1):
            param=(node+layout.uniform(-.21,.173))/(count+1)
            drift=layout.uniform(-.00136,.00136)
            knots.append(ip(raw,param)+right*drift)
        knots.append(raw[-1])
        if seed==128546:
            # Set the free end first. Carry the flex of the older wood
            # back to the preceding pair, so the weight of this season's
            # new branchlets reaches the fork on a continuous arc.
            a=self.path[-2]
            b=a.lerp(knots[0],.513)-Z*.011
            c=knots[2].lerp(knots[4],.667)+X*.016-Z*.006
            for j in range(5,9):
                knots[j]+=X*(.011*(9-j)/4.)
            end=(a,b,c,knots[5])
            # Keep the undisturbed bud direction as a reference for both
            # old laterals. Only the collar and first internode flex.
            self.path[-1]=bezier(end,.325)
            for j,t in enumerate((.608,.739,.877),2):
                knots[j]=bezier(end,t)
            a=self.path[1]
            d=knots[2]
            self.bow=(a,a+V((-.009,.064,.005)),d+V((.012,-.054,.032)),d)
            knots[0]=bezier(self.bow,.605)
            knots[1]=bezier(self.bow,.804)
        if seed in (128599,128652):
            # The opposite shoots leave a common socket nearly tangent to
            # the parent, then diverge and sag at unequal rates. Preserve
            # their existing leaf-bearing tips beyond the second node.
            a=bezier(self.bow,.46)
            forward=unit(bezier(self.bow,.49)-bezier(self.bow,.43))
            contact=unit(forward+X*(.19 if i==1 else -.154))
            finish=unit(knots[3]-knots[1])
            self.fork=(a,a+contact*(.012 if i==1 else .016),knots[2]-finish*.017,knots[2])
            knots[0]=a
            knots[1]=bezier(self.fork,.443 if i==1 else .49)
        # Small collar and gradual taper to the last nodal bud.
        radius=rng.uniform(.00219,.00327)
        radii=[(.00054+(radius-.00054)*(1.-j/(count+1))**.716)/self.metre
               for j in range(count+2)]
        self.carrier(knots,radii,self.bark*rng.uniform(.924,1.13),i)
        if seed==128546:self.hand=ip(knots,.613)
        if seed==128652:self.macro=(ip(knots,.591),face)
        turn=rng.uniform(-.811,.978)
        flip=rng.choice((-1,1))
        apical=rng.uniform(.89,1.115)
        for q in range(0 if seed==128546 else 1,count+2):
            t=q/(count+1)
            tangent=axis_at(knots,t)
            twist=.239*sin(.99*q)+turn*(t-.35)+.193*flip*((q%2)-.5)
            left,up=lean_across(tangent,face,twist)
            origin=knots[q]
            # The terminal shoot continues the axis. Its neighbors are
            # opposite, from the same node, with slightly different ages.
            top=q==count+1
            for sign in ((1,) if top else (-1,1)):
                pick=Random(8731*seed+q*833+sign*29)
                if not top and pick.random()<( .037 if active else .117):continue
                span=(.093-.027*smooth(.49,1.,t))*pick.uniform(.679,1.179)*apical
                if not active:span*=.919
                if top:
                    forward=unit(tangent+left*.174*flip-Z*.262)
                else:
                    forward=unit(left*sign+(pick.uniform(.061,.317)+.53*t*t)*tangent
                                 +up*pick.uniform(-.527,.372)-Z*pick.uniform(.119,.359))
                if seed==128546 and q==0:
                    forward=unit(left*sign+tangent*.337+Z*(.721 if sign>0 else -.248))
                    span*=.891 if sign>0 else .662
                if seed==128546 and q==1 and sign>0:
                    forward=unit(forward+Y*.359+Z*.834)
                    span*=.792
                if seed==128546 and 2<=q<=5:
                    # The pair immediately below the fork turns out of
                    # the main plane before hanging from its own weight.
                    if q==2 and sign>0:forward=unit(forward+Y*.622+Z*.349)
                    if q==3 and sign<0:forward=unit(-X*.83+Y*.58+Z*.142)
                    if q==4 and sign>0:forward=unit(X*.65+Y*.614-Z*.421)
                    if q==5 and sign<0:forward=unit(-X*.503+Y*.799-Z*.415)
                daylight=unit(up*.59+Z*.83+left*sign*.084,Z)
                tone=colour*pick.uniform(.791,1.039)*(.894+.124*t)
                self.short(origin,forward,span,daylight,pick,tone,part,seed,q,sign)

    def close_rachis(self,spine,dye,phase):
        """Bring the exposed axes to a small rounded end at full length."""
        tip=spine[-1]
        tangent=unit(tip-spine[-2])
        sheet=self.ribbons
        # The final cross-section ends in a repeated seam vertex.
        end=len(sheet.p)
        start=end-(5 if self.full_rib else 4)
        inset=.00028/self.metre
        radius=.000228/self.metre
        for i in range(start,end):
            radial=unit(V(sheet.p[i])-tip)
            sheet.p[i]=tuple(tip-tangent*inset+radial*radius)
            sheet.normals[i]=tuple(unit(radial+tangent*.382))
            u,v=sheet.uv[i]
            sheet.uv[i]=(u-inset,v)
            if i>start:
                point=sheet.v(tip,dye,(u,.5*(sheet.uv[i-1][1]+v)),phase,tangent)
                sheet.face(i-1,i,point)

    def short(self,base,tangent,span,face,pick,colour,part,seed,node,sign):
        self.ranks+=1
        roll=pick.uniform(-.476,.411)
        across,up=lean_across(tangent,face,roll)
        spine=curve(base,tangent,span,pick.uniform(-.198,.16),pick.uniform(.317,.832),
                    across,self.metre,6)
        twist=pick.uniform(-.634,.671)
        aspect=pick.uniform(.918,1.084)
        if self.detail>=2 or self.by_rachis:
            self.single_plate(spine,up,twist,colour,part,11 if sign<0 else 9,aspect)
            return
        # The rachis falls with its needles in autumn. UV.x is arc length
        # only on this narrow stem, so its wind offset is nearly zero.
        radii=[(.00053-.00031*(j/6))/self.metre for j in range(7)]
        phase=4.+part
        self.ribbons.strand(spine,radii,4 if self.full_rib else 3 if self.detail==0 else 2,
                            colour*V((.914,.766,.612)),part=phase)
        # Keep both ranks intact on the exposed side of the lake fork.
        # Most of the crown has the same rim as the other fine branches.
        exposed_fork=self.full_rib and self.finger==128546
        self.round_tip=exposed_fork and (
            seed==128652
            or seed==128546 and (node==3 or sign>0 and 1<=node<=6)
            or seed==128599 and sign>0 and node<=5
            or seed==128705 and sign<0 and node==4
            or seed==128758 and sign>0 and 1<=node<=5)
        # The lit half of the overhanging spur. Follow the final bend of each
        # paired rank without changing its socket, colour phase or leaf loss.
        in_reach=exposed_fork and (
            seed==128546 and 1<=node<=3
            or seed==128599 and 1<=node<=4
            or seed==128652 and 1<=node<=8
            or seed==128705 and sign<0 and node==4)
        shape=NEAR_PAIRS.get((seed,node,sign)) if exposed_fork else None
        if self.detail==0 and (exposed_fork or seed in (128773,131047)):
            self.close_rachis(spine,colour*V((.914,.766,.612)),phase)
        count=max(10,round(span/pick.uniform(.00318,.00421)))
        size=pick.uniform(.0117,.0146)*aspect
        breadth=pick.uniform(.00165,.001984)
        turn=pick.uniform(.214,.571)
        phi=pick.uniform(-pi,pi)
        # Missing ranks and small unilateral losses are more common near
        # the base. Keep paired insertions where both needles survive.
        loss=pick.uniform(.014,.119)
        retreat=pick.uniform(-.237,.292)
        # Age varies together along a short shoot. Paired leaves therefore
        # tend to dry together while retaining small differences in curl.
        age=Random((seed*41+node*1613+sign*113)*3)
        dry=age.uniform(-.239,.708)
        agephase=age.uniform(-pi,pi)
        spacing=[age.uniform(.621,1.378)*(.943+.19*sin(.547*i+phi)) for i in range(count)]
        weights=sum(spacing)
        offset=0.
        exposed=(seed,node,sign)==(128546,3,-1)
        for i in range(count):
            t=.046+.928*(offset+spacing[i]*pick.uniform(.248,.752))/weights
            offset+=spacing[i]
            socket=ip(spine,t)
            along=axis_at(spine,t)
            right,normal=lean_across(along,up,twist*t+.079*sin(6.29*t))
            if seed==128652 and node==6 and i==count//2 and sign>0:
                self.macro=(socket,normal)
            inc=.137+.843*t**3.6+.143*sin(phi+6.72*t)+pick.uniform(-.117,.174)
            envelope=(.727+.273*smooth(0.,.21,t))*(1.-.516*smooth(.691,1.,t))
            age_here=dry+.163*cos(3.71*t+agephase)+.216*(1.-t)
            for side in (-1,1):
                if pick.random()<loss*(1.39-.98*t):continue
                weather=smooth(.491,1.057,age_here+age.uniform(-.15,.161))
                tilt=retreat*sin(phi+9.16*t)+pick.uniform(-.211,.247)-weather*.213
                leaf=unit(side*right+(inc+pick.uniform(-.135,.141))*along+normal*tilt)
                neck=unit(along-leaf*along.dot(leaf),along)
                shade=unit(leaf.cross(neck)*side,normal)
                length=size*pick.uniform(.769,1.077)*envelope/self.metre
                width=breadth*pick.uniform(.799,1.116)*(1.-.153*weather)/self.metre
                bend=turn*pick.uniform(.584,1.213)+weather*.304
                hue=V((pick.uniform(.932,1.103),pick.uniform(.914,1.028),pick.uniform(.908,1.113)))
                tone=colour*hue*pick.uniform(.855,1.064)*(.913+.129*t)
                scorch=0.
                if exposed:
                    # Two small groups age together. Keep every socket on
                    # the existing axis, including the mate of a shed leaf.
                    if (i,side) in ((5,-1),(15,1)):
                        continue
                    inner=max(0.,1.-abs(i-6.)/3.4)
                    outer=max(0.,1.-abs(i-16.)/3.9)
                    inner*=1. if side<0 else .58
                    outer*=.54 if side<0 else 1.
                    scorch=inner+outer
                    # Fold the dry inner pair back against its neighbours.
                    # The older distal pair catches light on one edge.
                    leaf=unit(leaf+along*(.316*outer-.262*inner)
                              +shade*(.342*outer-.442*inner))
                    neck=unit(along-leaf*along.dot(leaf),along)
                    shade=unit(leaf.cross(neck)*side,normal)
                    length*=1.-.143*inner-.166*outer
                    width*=.978-.071*scorch
                    bend+=.45*inner+.294*outer
                    tone*=V((.961,.945,.936)).lerp(V((.723,.558,.531)),scorch)
                pose=needle_pose(shape,t,side,weather) if shape else None
                crease=None
                if in_reach:
                    # Paired leaves share the broad curve of their whorl, while
                    # the free apex rolls asymmetrically as the blade dries.
                    drift=sin(agephase+7.51*t)+.37*sin(phi+17.2*t)
                    slope=sin(phi+3.72*t+side*.52+2.17*weather)
                    tip=.48+.33*cos(bend*15.9+agephase+side*.717)
                    tip+=.19*cos(5.3*i+agephase+side*.784)
                    # A run of short leaves on the outside of a bend. Keep
                    # both points of insertion and let the older margins curl.
                    arc=.55*sin(18.*t+phi)+.45*cos(7.4*t+agephase)
                    flank=side*(.5+.5*sin(i*.732+agephase))
                    wear=smooth(.33,1.12,weather+.22*arc+.127*flank)
                    crease=(drift,slope,tip)
                    length*=1.+.046*arc+.032*flank-.068*wear
                    bend+=.119*arc*side+.157*wear
                    tone*=V((1.-.053*wear+.047*arc,1.-.117*wear+.023*arc,1.-.067*wear-.022*arc))
                    w0,q0,r0,b0=pose or (1.,0.,0.,0.)
                    pose=(w0*(.923+.024*drift-.027*wear),q0+.037*slope+.031*flank,
                          r0+.185*slope+side*.124*drift,b0+.024*drift+.024*arc)
                self.needle(socket,leaf,neck,shade,side,length,width,bend,tone,phase,weather,agephase,scorch,pose,crease)

    def needle(self,root,direction,across,up,sign,length,width,bend,colour,phase,weather,palette,scorch,pose,crease):
        self.count+=1
        target=self.ribbons
        # A flat two-ranked needle, slightly arched and waisted, with a
        # narrow basal neck, a real central rib, and a soft, blunt apex.
        if crease:
            # Keep the rib through the shoulder, then let it merge into
            # the flat, blunt apex. U stays attached during flexion.
            drift,slope,tip=crease
            shape=(.469+.031*drift,.399+.043*slope,.181+.124*tip,.088+.068*tip)
            ring=((0.,-.195),(0.,.195),(.118,-.318),(.118,.318))
            for t,w in [(.34,.506),(.614,shape[0]),(.835,shape[1]),(.963,shape[2])]:
                ring+=((t,-w),(t,0.),(t,w))
            ring+=((.992,-shape[3]),(.992,shape[3]),(1.,0.))
        elif self.full_rib:
            if pose:
                half=((0.,-.195),(.118,-.312),(.34,-.518),(.614,-.506),
                      (.835,-.49),(.963,-.292),(.992,-.157))
                rim=half+((1.,0.),)+tuple((t,-u) for t,u in reversed(half))
            else:
                rim=((0.,-.195),(.34,-.518),(.835,-.49),(.963,-.292),(1.,0.),
                     (.963,.292),(.835,.49),(.34,.518),(0.,.195))
                if self.round_tip:
                    # Subdivide only the crown of the blunt tip. Retain its
                    # centre, exact length, shoulders, curl and original base.
                    rim=rim[:4]+((.992,-.157),rim[4],(.992,.157))+rim[5:]
            ring=((.506,0.),)+rim
        elif self.detail==0:
            ring=((0.,-.208),(.333,-.52),(.837,-.487),(.98,-.218),
                  (.98,.218),(.837,.487),(.333,.52),(0.,.208))
        else:
            ring=((0.,-.26),(.559,-.559),(.99,-.327),(.99,.327),(.559,.559),(0.,.26))
        vertices=[]
        # Pale straw and oxidised bronze are restrained under backlighting.
        bronze=V((.876,.873,.684))
        straw=V((.891,1.151,1.343))
        cool=bronze.lerp(straw,smooth(-.74,.871,cos(palette)))
        roll=.106*sin(9.31*bend)+sign*.178*weather
        sample=supple_shape(direction,across,up,sign,length,width,bend,weather,roll,
                            pose) if pose else None
        for j,(t,u) in enumerate(ring):
            if sample and t>0.:
                ridge=(u==0. and t<.99) if crease else j==0
                pos,n=sample(t,u,ridge)
                if crease and t>.835:
                    # Curl only the unsupported margin, over the last millimetre.
                    lift=(.043*slope+.031*drift+.095*(tip-.5))*smooth(.835,1.,t)
                    pos+=n*(width*lift)
                    n=unit(n-direction*lift)
                point=root+pos
            else:
                z=length*((.061+.043*cos(6.19*bend))*4.*t*(1.-t)-bend*.413*t*t)
                z+=u*width*roll*t
                rib=width*(.099 if self.full_rib and not crease and j==0 else -.117*abs(u))
                curl=.071+sign*.082*sin(5.117*bend)+weather*.076
                point=root+direction*(length*t)+across*(width*u+curl*length*t*t)+up*(z+rib)
                n=unit(up+across*(u*.487-roll*t)+direction*(.534*(2*t-1.)+t*bend*.543))
            value=.758+.284*t+.058*u
            if t>.79:value+=.064
            if crease:
                if u==0. and t<.99:value*=1.023
                value*=1.-.114*smooth(.595,1.,t)*(.86+.14*drift)
            elif self.full_rib and j==0:value*=1.119
            age=weather*(.193+.807*smooth(.146,1.,t))
            pigment=colour*V((1.,1.,1.)).lerp(cool,age)
            if scorch:
                pigment*=V((1.,1.,1.)).lerp(V((.624,.456,.414)),scorch*smooth(.48,.98,t))
            vertices.append(target.v(point,pigment*value,(t,.5+.89*u),phase,n))
        order=vertices if sign>0 else vertices[::-1]
        if self.full_rib:
            def surface(*indices):
                if sign<0:indices=indices[::-1]
                target.face(*(vertices[i] for i in indices))
            if crease:
                surface(0,2,3,1)
                surface(2,4,5)
                surface(2,5,3)
                surface(3,5,6)
                for j in (4,7,10):
                    surface(j,j+3,j+4,j+1)
                    surface(j+1,j+4,j+5,j+2)
                surface(13,16,14)
                surface(14,16,17)
                surface(14,17,15)
                surface(16,18,17)
                return
            if pose:
                # Keep the centre vein slightly raised. Tie the blade across
                # its width at the stem and the apex to follow the roll.
                for j in (1,2,5,6):
                    surface(j,j+1,15-j,16-j)
                surface(7,8,9)
                for start,stop in ((3,4),(4,5),(5,11),(11,12),(12,13),(13,3)):
                    surface(0,start,stop)
                return
            rim=vertices[1:] if sign>0 else vertices[:0:-1]
            for a,b in zip(rim,rim[1:]+rim[:1]):
                target.face(vertices[0],a,b)
        elif self.detail==0:
            a,b,c,d,e,f,g,h=order
            target.face(a,b,g,h)
            target.face(b,c,f,g)
            target.face(c,d,e,f)
        else:
            a,b,c,d,e,f=order
            target.face(a,b,e,f)
            target.face(b,c,d,e)

    def single_plate(self,spine,up,twist,colour,part,cell,aspect):
        self.panels+=1
        target=self.leaves
        x,y=self.profiles[cell]['size']
        width=x*aspect*.977/self.metre
        if self.detail==3:width*=1.064
        last=None
        stations=(.022,.974) if self.detail==3 else (.022,.336,.654,.974)
        for j,v in enumerate(stations):
            t=(v-.022)/.952
            p=ip(spine,t)
            tangent=axis_at(spine,t)
            roll=twist*(.169+.662*t if self.detail==3 else t)
            along,normal=lean_across(tangent,up,roll)
            row=[]
            for u in (-.482,.482):
                uv=(2.+(cell%4+.5+u)*.25,(cell//4+v)*.25)
                row.append(target.v(p+along*(width*u),colour*(.863+.115*t),uv,
                                    part,unit(normal+along*(.38*u))))
            if last:target.face(last[0],last[1],row[1],row[0])
            last=row

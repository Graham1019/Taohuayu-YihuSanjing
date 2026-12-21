"""The five other stone finials, modelled in the frame of the post socket.
For an unobscured view, isolate the linked copies in collection 07.
"""
from math import sin,cos,pi,tau
from relief import (Shell,cubic,lerp,sweep,turned,orb,shell_leaf)


def lobed(s,shell,mat,shade):
    # A fan at each pole avoids the unstable tessellation of the deep
    # scalloped outline. Every radial line stays inside the section.
    loops=[s.line(ring,shade) for ring in shell]
    for p,q in zip(loops,loops[1:]):s.stitch(p,q,mat,soft=True)
    for ring in (loops[0],loops[-1]):
        ctr=tuple(sum(s.v[i][k] for i in ring)/len(ring) for k in range(3))
        j=s.line([ctr],shade)[0]
        for i,v in enumerate(ring):s.face((ring[i-1],v,j),mat)
    return loops


def flutes(s,ctr,profile,n,mat,shade=1.,phase=0.,depth=.24):
    """Connected, grooved stone. Radius and phase vary at each height.

    Profile rows = y, long radius, transverse radius, displacement across,
                   depth of cut between ridges, rotation (fractions of pitch).
    """
    x0,y0,z0=ctr
    shell=[]
    for y,x,z,w,h,q in profile:
        loop=[]
        for j in range(3*n):
            t=tau*(j/3+q)/n+phase
            r=1.-h*(1 if j%3==0 else .09)
            loop.append((x0+r*x*cos(t),y0+y,z0+w+r*z*sin(t)))
        shell.append(loop)
    loops=s.loft(shell,mat,shade,soft=True)
    for ring in loops:
        for j,v in enumerate(ring):
            if j%3==0:s.col[v]=(shade*(1.-depth),)*3


def guardian(B):
    """P09-26 and P09-08. Weight on the haunches; the chin projects above
    the little ball. Open triangles of air between forelegs and tucked hocks.
    """
    a,b,c=Shell(),Shell(),Shell()
    stone,polish,shadow,cut=B.rail,B.title,B.inset,B.cut
    a.shaft(0,0,[(-.006,.248,.25),(.007,.248,.25),(.019,.237,.235)],stone,.953,.006)
    turned(a,(0,0,0),[(.017,.069,.056,.0,-.047),(.043,.084,.072,.0,-.044),
           (.083,.088,.078,.0,-.043),(.129,.086,.085,.0,-.023),
           (.158,.1,.085,.0,.006),(.189,.098,.081,.0,.018),
           (.227,.079,.069,.0,.036),(.239,.064,.056,.0,.035)],stone,11,.91,.84)
    turned(a,(0,0,0),[(.207,.062,.049,0,.046),(.235,.086,.071,0,.056),
           (.26,.099,.077,0,.053),(.296,.107,.084,0,.041),(.319,.097,.081,0,.034),
           (.338,.083,.079,0,.029),(.352,.045,.054,0,.028),(.356,.015,.032,0,.025)],
           stone,13,.974,.74)
    # Upper jaw, two lips and the dark slot of the mouth.
    orb(a,(0,.237,.119),(.067,.025,.031),cut,.832,9,4)
    turned(a,(0,0,.112),[(.196,.031,.028),(.208,.065,.044),(.221,.075,.046),
           (.229,.068,.045),(.233,.052,.032)],stone,12,.958,.89)
    turned(a,(0,0,.121),[(.272,.02,.029),(.281,.032,.037),(.29,.041,.041),
           (.298,.038,.034),(.306,.026,.022),(.314,.012,.013)],stone,11,.974,.79)
    sweep(c,[(-.032,.299,.137),(-.023,.298,.152),(0,.299,.158),(.021,.298,.153),
             (.032,.3,.139)],.0052,polish,.961,5)
    sweep(c,[(-.044,.231,.151),(-.02,.228,.157),(.002,.224,.161),(.021,.228,.158),
             (.045,.231,.15)],.0042,stone,1.018,5)
    for k in (-1,1):
        # Bent legs have separate carved pads, individual toes and short cuffs.
        turned(a,(k*.062,0,.049),
               [(.018,.028,.035,0,.031),(.033,.038,.042,0,.025),(.051,.025,.026,0,.019),
                (.083,.027,.029,0,.021),(.124,.039,.039,0,.019),(.161,.045,.041,0,.013),
                (.194,.033,.039,0,.003),(.206,.021,.032,0,.001)],stone,8,.994,.834)
        orb(a,(k*.064,.073,-.068),(.045,.057,.049),stone,.913,8,4)
        orb(a,(k*.078,.034,-.047),(.039,.019,.057),stone,.865,7,3)
        sweep(b,[(k*.073,.025,-.105),(k*.102,.045,-.084),(k*.11,.053,-.049),
                 (k*.102,.048,-.029),(k*.081,.031,-.006)],.0072,polish,.91,5)
        for i in (-1,0,1):
            orb(c,(k*.063+i*.019,.029,.107),(.012,.013,.019),polish,.938,5,3)
            orb(c,(k*.089,.028,-.029+.015*i),(.023,.011,.009),stone,.89,5,3)
        if k>0:
            flutes(b,(.036,.066,.104),[(-.037,.009,.008,0,.07,0),
                  (-.024,.026,.029,0,.13,.21),(.002,.033,.036,0,.16,.42),
                  (.027,.022,.024,0,.181,.69),(.034,.009,.009,0,.22,.87)],
                  6,stone,.952)
            sweep(c,[(.018,.05,.128),(.036,.056,.138),(.05,.062,.13),(.058,.081,.108)],
                  .0037,polish,.96,5)
        # Narrow side ribbons. One disappears into the flank, the other
        # rises to the nape, so the silhouette turns in a grazing view.
        for j in range(2):
            pts=cubic((k*(.091-.004*j),.051+.004*j,.07),(k*.097,.092,.02),
                      (k*.116,.124,.047),(k*.11,.18,.019-.012*j),5)
            sweep(c,pts,[.003,.004,.006,.006,.007,.009],stone,.982,5)
        # Free ears with a lower bowl and rolled outer lip.
        orb(a,(k*.096,.278,.061),(.035,.033,.051),stone,.931,8,4)
        orb(b,(k*.11,.274,.087),(.017,.012,.015),cut,.814,7,3)
        sweep(c,[(k*.091,.256,.118),(k*.109,.259,.105),(k*.126,.27,.082),
                 (k*.132,.284,.066),(k*.122,.293,.046),(k*.104,.29,.042)],
              [.006,.008,.008,.009,.008,.006],polish,.982,5)
        # Cheek lobes and almond eyes are under the broken angular brows.
        turned(a,(0,0,.124),[(.239,.017,.021,k*.055,.002),
                (.249,.034,.036,k*.043,.006),(.261,.042,.041,k*.04,.001),
                (.271,.041,.038,k*.038,.002),(.283,.029,.031,k*.032,-.001),
                (.292,.022,.014,k*.027,-.005)],stone,10,.999,.852)
        orb(b,(k*.021,.29,.155),(.01,.007,.007),cut,.831,7,3)
        orb(b,(k*.058,.31,.11),(.023,.017,.021),stone,.939,9,4)
        orb(c,(k*.057,.312,.128),(.009,.008,.006),shadow,.934,7,3)
        sweep(c,[(k*.035,.305,.124),(k*.047,.299,.126),(k*.065,.3,.125),
                  (k*.082,.31,.109)],.0045,stone,.975,5)
        for j in range(3):
            pts=cubic((k*(.013+.007*j),.307+.008*j,.123-.005*j),
               (k*.046,.33+.01*j,.126-.005*j),(k*.081,.321+.011*j,.132),
               (k*(.111-.005*j),.319+.008*j,.057-.017*j),6)
            sweep(b if j==0 else c,pts,[.006,.009,.008,.005,.007,.009,.007],
                  stone,1.-.042*j,6 if j==0 else 4)
        for i in range(2):
            p=cubic((k*.021,.255+.011*i,.16),(k*.042,.244+.011*i,.165),
                    (k*.067,.246+.011*i,.157),(k*.08,.268,.115),5)
            sweep(c,p,.0033,stone,.959,5)
        for j in (0,1):
            points=cubic((k*(.032+.01*j),.329+.005*j,.071),
                         (k*.046,.375,.046),(k*.054,.343,-.028),
                         (k*.033,.302,-.073),6)
            sweep(c,points,.0062,stone,.936+.031*j,5)
        sweep(b,[(k*.049,.249,.148),(k*.053,.239,.148),(k*.052,.226,.144)],
              [.006,.005,.0019],polish,.992,6)
    # Combed mane and separate mass behind both ears.
    flutes(b,(0,0,0),[(.171,.09,.094,.021,.07,.27),(.177,.112,.124,.022,.107,.26),
            (.189,.122,.141,.022,.126,.32),(.21,.116,.117,.025,.149,.47),
            (.229,.11,.098,.029,.106,.36),(.256,.099,.09,.031,.081,.08)],
            18,stone,.918,phase=.033)
    flutes(b,(0,0,0),[(.246,.087,.078,.007,.09,-.01),(.264,.117,.099,.006,.162,.03),
            (.28,.124,.107,.008,.104,.16),(.303,.101,.097,.006,.099,.48),
            (.317,.081,.081,.009,.091,.62)],12,stone,.921)
    # Low, asymmetrical hooked tail on the reverse.
    p=cubic((-.049,.064,-.101),(.041,.021,-.13),(.073,.105,-.1),(.02,.131,-.098),7)
    p+=cubic(p[-1],(-.063,.157,-.091),(-.046,.092,-.138),(.005,.103,-.123),5)[1:]
    sweep(b,p,[.011,.011,.013,.015,.016,.017,.019,.021,.018,.016,.013,.01,.006],stone,.949,7)
    for i in (-1,1):
        q=[(x+i*.009,y,z-.009) for x,y,z in p[2:9]]
        sweep(c,q,.0036,polish,.931,4)
    return a,b,c


def quarter(i,x,y,z):
    return ((x,y,z),(-z,y,x),(-x,y,-z),(z,y,-x))[i%4]


def stud(s,u,v,w,r,depth,q,mat,shade=.979,n=6):
    # A small pellet cut in a plane on the side of a post.
    def ring(zz,a):
        return [quarter(q,u+a*cos(tau*j/n),v+a*sin(tau*j/n),zz) for j in range(n)]
    ix=s.loft([ring(w,r),ring(w+depth,r*.75)],mat,shade,soft=True)
    for j in ix[0]:s.col[j]=(shade*.693,)*3


def curl(s,u,v,r,k,q,mat,seed,surface):
    """A shallow coiled crest, with both sides buried in the carved rib."""
    rings=[]
    for j in range(13):
        t=j/12
        a=(.72+2.16*t)*pi+.035*sin(seed)
        radius=r*(.217+.783*t)
        width=.00165+.00355*t
        path=[]
        # Ray-project the path onto the rolled face. A planar coil
        # would stand clear of its parent when seen from the next face.
        start=quarter(q,u+radius*cos(a),v+k*radius*sin(a),.16)
        direction=quarter(q,0.,0.,-1.)
        hit,_,_,distance=surface.ray_cast(start,direction,.08)
        assert hit is not None
        for d,z in ((-width,-.006),(0.,.003-.002*t**8),(width,-.0062)):
            rr=radius+d
            x,y=u+rr*cos(a),v+k*rr*sin(a)
            path.append(quarter(q,x,y,.16-distance+z))
        ring=s.line(path,1.047)
        s.col[ring[0]]=(.635,.643,.627)
        s.col[ring[-1]]=(.788,.797,.782)
        rings.append(ring)
    for a,b in zip(rings,rings[1:]):s.stitch(a,b,mat,soft=True)
    for ring in (rings[0],rings[-1]):s.face(ring,mat)


def ripples(B):
    """P09-30. Six pitches across each face, including the corner return.
    The upper and lower waists curve in opposing directions.
    """
    a,b,c=Shell(),Shell(),Shell()
    mat=B.rail
    a.shaft(0,0,[(-.007,.253,.253),(.011,.242,.242),(.067,.173,.173),
          (.119,.169,.169),(.174,.223,.223),(.181,.242,.242),(.188,.251,.251),
          (.193,.252,.252),(.197,.225,.225),(.222,.196,.196),(.269,.163,.163),
          (.311,.17,.17),(.362,.229,.229),(.374,.254,.254),(.381,.254,.254),
          (.415,.21,.21),(.418,.206,.206)],mat,.901,.006)
    # P09-30 and 10141520712, front, quarter and from the lake. Each side
    # has five complete turns and one plain roll shared across the corner.
    # Radius, undercut and offset in pitches are deliberately separate.
    levels=[(.004,.116,.011,.861),(.022,.130,.012,.894),
            (.043,.126,.012,.792),(.073,.107,.009,.501),(.092,.099,.008,.355),
            (.107,.098,.008,.267),(.121,.102,.009,.201),(.137,.113,.011,.164),
            (.158,.128,.012,.094),(.178,.123,.011,.074),(.185,.113,.011,.072)]
    for k in (1,-1):
        sections=[]
        def yy(y):
            return y if k>0 else .379-y
        for y,w,d,offset in levels:
            row=[]
            for j in range(24):
                for t,groove in ((0.,1.),(.255,.14),(.50,0.),(.745,.14)):
                    i=j+t+offset
                    q=int(i//6)
                    radius=w-d*groove
                    x=radius*((i-6*q)/3-1)
                    # The next side starts at the preceding side's right
                    # corner. Passing +q here would cross the shaft.
                    row.append(quarter(-q,x,yy(y),radius))
            sections.append(row)
        rings=lobed(b,sections,mat,.988)
        for row in rings:
            for v in row[::4]:b.col[v]=(.733,.752,.735)
        from mathutils.bvhtree import BVHTree
        surface=BVHTree.FromPolygons(b.v,b.f)
        for y,w,d,offset in (levels[1],levels[-3]):
            for q in range(4):
                for j in range(5):
                    x=w*((j+.5+offset)/3-1)
                    curl(c,x,yy(y),.0146,k if y<.1 else -k,-q,mat,j+q,surface)
    return a,b,c


def square_lotus(B):
    """P09-25. Forty-eight separate flared lobes on three stepped courses.
    The points at the belt face one another. The top row overlaps the neck.
    """
    a,b,c=Shell(),Shell(),Shell()
    mat=B.rail
    a.shaft(0,0,[(-.005,.211,.211),(.013,.213,.213),(.071,.249,.249),
                (.086,.248,.248),(.188,.202,.202),(.208,.205,.205),
                (.212,.253,.253),(.225,.249,.249),(.348,.211,.211),
                (.354,.209,.209)],mat,.854,.002)
    for band,(root,tip,w0,w1) in enumerate(((.001,.078,.104,.126),(.204,.081,.102,.126),
                                              (.353,.212,.105,.127))):
        up=1 if band==0 else -1
        for q in range(4):
            for j in range(4):
                phase=1.71*j+.85*q-.551*band
                def surface(t,u):
                    knot=t**3.9
                    y=lerp(root,tip,t)-up*abs(u)**.615*.027*knot
                    y+=.0013*sin(phase+u*.71)*knot
                    width=lerp(w0,w1,t)
                    xx=width*(j-1.5+.487*u)/2
                    d=.0038*(1.-u*u)+.0021*sin(t*pi)
                    p=quarter(q,xx,y,width+d)
                    return p,quarter(q,0,0,1.)
                shell_leaf(b,(0.,0.,0.),surface,.0086,mat,1.+.014*sin(phase),2,3)
                # A single chased contour runs from one shoulder to the other.
                pts=[]
                for t,u in ((.06,-.92),(.54,-.92),(.876,-.87),(.978,0.),
                            (.876,.87),(.54,.92),(.06,.92)):
                    p,_=surface(t,u)
                    pts.append(p)
                sweep(c,pts,.00197,B.echo,.883,3)
    return a,b,c


def fruit(B):
    """P09-28. Pomegranate bowl, leaf engraving, bead string and rolled crown."""
    a,b,c=Shell(),Shell(),Shell()
    mat,echo=B.rail,B.echo
    a.shaft(0,0,[(-.005,.251,.251),(.009,.239,.239),(.036,.205,.205),
                (.064,.179,.179),(.088,.171,.171)],echo,.99,.013)
    profile=[(.055,.086),(.078,.093),(.106,.104),(.145,.113),(.179,.115),(.209,.111),
             (.231,.106),(.262,.094),(.29,.071),(.315,.046),(.337,.039),(.347,.037)]
    turned(a,(0,0,0),[(h,r,r) for h,r in profile],mat,22,1.012)
    for j in range(12):
        theta=tau*(j+.5)/12
        drift=.0023*sin(1.837*j)
        def lower(t,u):
            a=theta+u*(.258-.034*t)+.049*t
            z,x=sin(a),cos(a)
            y=lerp(.006+.017*abs(u)**.81,.081,t)
            r=.091+.033*(1.-t)**1.185+.0052*(1-u*u)
            r+=.094*(1./max(abs(x),abs(z))-1.)*(1.-t)**1.86
            return (r*x,y,r*z),(x,0,z)
        shell_leaf(b,(0,0,0),lower,.011,mat,.998,2,3)
        def upper(t,u):
            a=theta+u*.262+.032*sin(pi*t)
            z,x=sin(a),cos(a)
            y=lerp(.084,.17-.021*abs(u)**.82+drift,t)
            r=.096+.021*t+.0034*sin(t*pi)+.0052*(1-u*u)
            return (r*x,y,r*z),(x,0,z)
        shell_leaf(b,(0,0,0),upper,.014,mat,.962+drift*8.,2,3)
    for j in range(26):
        theta=j*tau/26+.063
        orb(c,(.094*cos(theta),.08,.094*sin(theta)),(.0128,.0127,.0128),
            mat,.978,6,3)
    for j in range(5):
        curl_angle=tau*j/5+.113
        x,z=cos(curl_angle),sin(curl_angle)
        # Each scroll of the calyx folds back on its own rolled edge.
        pts=[(x*.039+t*z,.349+.006*sin(j+t*72),z*.039-t*x) for t in (-.024,0.,.024)]
        sweep(b,pts,[.019,.025,.021],mat,.968,9)
        u,v,w=pts[-1]
        orb(c,(u+.002*z,v,w-.002*x),(.015,.014,.015),echo,.947,6,3)
    def rib(t,q,j):
        h=.159+t*.177
        r=0.
        for (y0,r0),(y1,r1) in zip(profile,profile[1:]):
            if y0<=h<=y1:
                r=lerp(r0,r1,(h-y0)/(y1-y0))
                break
        phase=tau*j/4+pi*.34+.283*t
        angle=phase+.301*q*(1.-t*.512)
        return ((r+.001)*cos(angle),h,(r+.001)*sin(angle))
    for j in range(4):
        for k in (-1,1):
            pts=[rib(i/6,k,j) for i in range(7)]
            sweep(c,pts,.00248,B.cut,.908,4)
            for w in (0.,.211,.437):
                pts=[rib(.012+w+.164*i/3,k*i/3,j) for i in range(4)]
                sweep(c,pts,.00196,echo,.975,4)
        sweep(c,[rib(i/6.,0,j) for i in range(7)],.0028,mat,.982,4)
    return a,b,c


def water_dragon(B):
    """P09-27. Clouds lap around a rounded post. The broad ripple at the
    base rises into a narrow jet under the muzzle. The fish is in half relief.
    """
    a,b,c=Shell(),Shell(),Shell()
    mat,trim,shade,cut=B.rail,B.title,B.inset,B.cut
    turned(a,(0,0,0),[(-.004,.12,.12),(.046,.117,.119),(.092,.11,.109),
           (.146,.112,.112),(.228,.111,.11),(.308,.114,.111),
           (.367,.118,.111),(.408,.11,.103),(.439,.08,.086),(.454,.034,.043),
           (.462,.02,.024)],mat,15,.912,.878)
    # A crown of ripples. The same lifting motion continues into the jet.
    flutes(b,(0,0,0),[(.001,.123,.121,0.,.079,0.),(.019,.124,.126,0.,.083,.21),
          (.043,.139,.134,0.,.107,.36),(.065,.121,.12,0.,.079,.24),
          (.08,.109,.106,0.,.09,.061)],21,mat,.989,.01)
    for j in range(21):
        d=tau*(j+.875)/21
        u,v=cos(d),sin(d)
        ctr=(.128*u,.051,.123*v)
        orb(c,ctr,(.0145,.014,.015),mat,.967,5,3)
    flutes(b,(0,0,.114),[(.04,.071,.018,0.,.106,.22),(.077,.058,.023,0.,.169,.03),
           (.119,.042,.019,.006,.09,.28),(.182,.024,.018,.009,.144,.03),
           (.255,.012,.014,.018,.094,.31),(.279,.016,.014,.017,.07,.132)],
           9,trim,.954,depth=.274)
    # A short eye ridge and an extended face, pitched down toward the spout.
    turned(a,(0,0,.097),[(.245,.021,.027),(.266,.041,.038),(.289,.051,.052),
           (.317,.041,.044),(.354,.067,.032),(.385,.073,.026),
           (.413,.046,.022),(.427,.019,.011)],mat,12,1.0,.843)
    for k in (-1,1):
        orb(b,(k*.044,.346,.119),(.024,.024,.022),shade,.974,8,4)
        orb(c,(k*.044,.35,.133),(.012,.012,.01),cut,.976,6,3)
        orb(b,(k*.023,.298,.138),(.021,.017,.019),mat,.98,7,4)
        orb(c,(k*.021,.296,.154),(.009,.007,.004),cut,.834,5,3)
        sweep(b,[(k*.013,.383,.106),(k*.054,.396,.086),(k*.092,.395,.062),
                 (k*.111,.409,.011),(k*.106,.417,-.02)],
              [.012,.014,.026,.021,.012],mat,.984,7)
        brow=cubic((k*.008,.352,.132),(k*.041,.391,.139),
                   (k*.074,.381,.121),(k*.111,.377,.063),6)
        sweep(b,brow,[.011,.015,.016,.014,.012,.009,.006],mat,1.,6)
        sweep(c,[(k*.015,.35,.131),(k*.031,.342,.136),(k*.054,.325,.121),
                 (k*.081,.329,.104),(k*.097,.347,.086)],.0051,shade,.962,4)
        # Paired moustaches curl above the water and the long gill.
        pts=cubic((k*.008,.283,.146),(k*.049,.305,.158),
                  (k*.073,.264,.102),(k*.095,.292,.08),5)
        pts+=cubic(pts[-1],(k*.105,.314,.067),(k*.091,.32,.086),
                  (k*.081,.302,.095),4)[1:]
        sweep(c,pts,.0068,mat,1.009,5)
        sweep(b,[(k*.035,.285,.116),(k*.028,.268,.144),
                 (k*.026,.255,.139)], [.011,.008,.003],trim,.949,5)
    # Scrolling heads in three-quarter view, graded by height. Paths are
    # on the rounded cylinder, independent of the observer.
    for j in range(7):
        d,h=((.39,.424),(-.63,.392),(.689,.301),(2.363,.243),
             (-.524,.195),(3.416,.336),(-1.996,.141))[j]
        def roll(t):
            q=4.81*t+.81
            phase=d+.374*cos(q)*t
            r=.119+.007*sin(pi*t)
            if h>.389:r-=.014
            return r*cos(phase),h+.043*sin(q)*t,r*sin(phase)
        orb(b,(.109*cos(d),h,.112*sin(d)),(.031,.028,.029),mat,.957,7,4)
        pts=[roll(t/7) for t in range(8)]
        sweep(c,pts,[.004,.005,.006,.007,.008,.009,.009,.008],mat,.938,5)
        x,y,z=pts[-1]
        sweep(b,[(x,y,z),(.117*cos(d+.55),y-.018,.117*sin(d+.55)),
                 (.117*cos(d+.853),y-.011,.117*sin(d+.853)),
                 (.112*cos(d+1.11),y+.008,.112*sin(d+1.11))],
                 [.008,.01,.012,.006],mat,.946,5)
    # Carp descends on one side and flicks its tail into the jet.
    path=[(.082,.243,-.072),(.106,.208,-.061),(.119,.169,-.028),
          (.115,.136,.013),(.099,.125,.056),(.081,.126,.083)]
    sweep(a,path,[.024,.029,.031,.026,.017,.012],mat,.953,8)
    for k in (-1,1):
        p=cubic(path[-1],(.061,.126+k*.024,.113),(.071,.142+k*.029,.123),
                (.036,.142+k*.044,.132),5)
        sweep(b,p,[.009,.013,.014,.012,.007,.003],trim,.941,6)
    for i in range(3):
        u=i*.021
        sweep(c,[(.108,.18-u,-.034+u),(.131,.166-u,-.022+u),
                 (.139,.16-u,-.016+u),(.134,.157-u,-.008+u),
                 (.111,.166-u,.005+u)],.0021,shade,.934,4)
    # Layered vapour around the roundel backs. The scroll profile nearly
    # disappears and then steepens over the crest of the cloud.
    for i in range(4):
        pts=[]
        for j in range(19):
            t=j/18.
            q=2.14+4.144*t+.412*sin(5*t+i)
            r=.114+.003*sin(i+q*3.)
            h=.135+.064*i+.013*sin(5.*q+.784*i)+.029*sin(q*2.18)
            pts.append((r*cos(q),h,r*sin(q)))
        sweep(c,pts,[.004+.006*sin(j*pi/18.) for j in range(19)],mat,.955+.016*i,4)
    return a,b,c

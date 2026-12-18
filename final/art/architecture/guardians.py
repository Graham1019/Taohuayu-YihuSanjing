"""Fuxing gate. Assumed carving details within the original gate measurements.

Drawing axes are horizontal right, forward depth, and height
(relative to the lion's bedding). Clay converts the front axis to Blender -Y.
"""
from math import cos, sin, pi, tau
from woodshop import Finish, STONE, V, X,Y,Z, Bay, profile
from carving import Clay, retain

GNEISS=Finish('Gate guardian | 青灰石雕',0x8D9890,STONE,.79,painted=True)
EDGE=Finish('Wear | 石筋',0x8B9388,STONE,.77)
FOLD=Finish('Patina | 旧石',0x788175,STONE,.84)
REVEAL=Finish('Aperture | 凹槽',0x5B6358,STONE,.84)
PAVILION=Finish('Carved footing | 束腰',0x939387,STONE,.82)
BLOCK=Finish('Pedestal | 石座',0x898B80,STONE,.86)
CHAMFER=Finish('White edge | 石脚',0xABA99A,STONE,.78)
SEAT=.336


def knot(c,normal,east,r,phase,turn=1.,wave=1.):
    u,v,d=V(east).normalized(),V(normal).cross(V(east)).normalized(),V(normal)
    path=[]
    for i in range(18):
        t=i/17
        a=phase+turn*t*6.01
        p=V(c)+r*((1.-.835*t)*(cos(a)*u+wave*sin(a)*v)+.146*t*d)
        path.append((*p,r*(.294-.107*t)))
    return path


def crouch(c,k):
    # A broad haunch braced under the leaning neck. Follow the tilt of
    # the spine with the planes of the rib cage rather than stacking rings.
    m,t=c.mass,c.stroke
    m((0,-.163,.33),(.326,.314,.315),.032)
    m((0,-.014,.515),(.292,.323,.386),.081,(-.39,0,0))
    m((.009*k,.068,.703),(.314,.296,.25),.082,(-.54,0,0))
    m((0,-.19,.18),(.241,.224,.133),.048)
    for side in (-1,1):
        def put(x,y,z):return side*x,y,z
        def press(lines,k=.02):t([(side*a,b,h,r) for a,b,h,r in lines],k)
        # Rest the heel on the bed and bring the bent knee forward.
        m(put(.218,-.205,.269),(.162,.196,.238),.038,(-.45,.144*side,.093*side))
        m(put(.238,-.107,.347),(.134,.225,.155),.042,(-.233,.194*side,0))
        press([(.267,-.074,.351,.085),(.307,-.126,.262,.082),
               (.274,-.312,.148,.085),(.246,-.345,.081,.078)],.018)
        m(put(.226,-.197,.073),(.128,.222,.074),.016)
        for j in (-1,0,1):
            m(put(.248+.068*j,-.027-.021*abs(j),.055),(.045,.079,.056),.011,
              (0,.156*j,-side*j*.24))
        # Broad knee, then a narrow swept ridge over the heel.
        press([(.329,-.008,.353,.028),(.363,-.098,.294,.037),
               (.365,-.174,.254,.028),(.335,-.242,.19,.019)],.021)
        m(put(.212,.114,.559),(.155,.165,.214),.044,(.29,.087*side,.017))
        raised=side==k
        # The two paws do not rest on the same level. The outer foot
        # reaches over the rolled tassel. The other pushes into the ledge.
        if raised:
            press([(.214,.078,.625,.131),(.246,.126,.498,.116),(.265,.227,.439,.099),
                   (.261,.292,.451,.102),(.215,.36,.472,.107)],.04)
            m(put(.217,.368,.435),(.138,.117,.096),.029,(.398,.008,.036))
            for j in (-1.5,-.5,.5,1.5):
                x=.209+j*.061
                h=.417-.019*abs(j)-.011*j
                edge=.462-.016*j*j
                press([(x,edge-.075,h+.057,.046),(x,edge,h+.014,.041),
                       (x+.006*j,edge+.014,h-.049,.037)],.011)
            # A captured brocade bundle and the two folded ends of the streamer.
            m(put(.196,.309,.233),(.176,.164,.17),.015)
            press([(.182,.312,.261,.082),(.212,.309,.177,.076),(.223,.306,.061,.067)],.007)
            press([(.254,.394,.401,.035),(.303,.374,.319,.043),(.317,.393,.182,.032),
                   (.349,.391,.107,.039),(.282,.411,.061,.056)],.013)
        else:
            press([(.193,.065,.611,.135),(.218,.163,.476,.104),(.196,.182,.312,.091),
                   (.187,.223,.197,.095),(.208,.297,.16,.086)],.034)
            m(put(.194,.318,.054),(.12,.101,.062),.02)
            m(put(.198,.318,.109),(.134,.137,.095),.016,(0,-.113*side,.148*side))
            press([(.252,.103,.451,.048),(.287,.131,.362,.037),(.249,.196,.265,.02)],.013)
            for j in (-1.5,-.5,.5,1.5):
                x=.197+j*.061
                h=.077-.007*j
                edge=.459-.014*j*j
                press([(x,.349,.12,.05),(x,edge-.027,h+.023,.045),
                       (x+.007*j,edge,h-.024,.039)],.009)
        # A relief ridge over the scapula. The flanks see two distinct turns.
        press([(.193,.093,.674,.091),(.295,.033,.624,.083),(.309,-.069,.497,.044),
               (.281,-.096,.463,.024)],.018)

    # Lift the tail over the outer haunch with an opening below the plume.
    t([(k*.062,-.385,.21,.101),(k*.111,-.459,.345,.091),
       (k*.173,-.492,.501,.078),(k*.184,-.462,.633,.067),
       (k*.172,-.403,.739,.071),(k*.116,-.322,.779,.058),
       (k*.025,-.301,.763,.041)],.014)
    t([(-k*.008,-.304,.76,.032),(-k*.028,-.331,.734,.062),
       (k*.035,-.399,.692,.054),(k*.043,-.422,.596,.042)],.013)
    t([(k*.119,-.493,.416,.033),(k*.047,-.519,.49,.044),
       (k*.023,-.491,.571,.054),(k*.069,-.414,.696,.043),
       (k*.114,-.37,.741,.031)],.012)
    # Breast strap crosses behind the forelimbs. Carve a folded silken knot
    # into the block under the throat, and let the bell hang just below it.
    for side in (-1.,1.):
        t([(side*.036,.319,.526,.04),(side*.123,.286,.56,.042),
           (side*.219,.249,.61,.044),(side*.31,.197,.661,.043),
           (side*.342,.062,.699,.046),(side*.308,-.058,.735,.037)],.014)
        m((side*.063,.332,.537),(.059,.03,.048),.013,(-.182,-.377*side,.024))
        t([(side*.049,.341,.507,.014),(side*.102,.312,.456,.025),
           (side*.114,.281,.392,.026),(side*.132,.265,.362,.023)],.009)
    m((0,.362,.54),(.048,.043,.047),.009)
    m((0,.331,.418),(.082,.072,.075),.014)
    m((0,.316,.46),(.059,.046,.068),.014)


def mask(c,k):
    m,t,incise=c.mass,c.stroke,c.cut
    # Head breadth, chin and a separate cheek break under the eye.
    m((.004*k,.132,.917),(.306,.263,.254),.07,(-.115,0,.021*k))
    m((0,.227,.819),(.228,.187,.158),.046)
    m((0,.35,.702),(.199,.148,.083),.034)
    m((0,.365,.689),(.117,.106,.084),.024)
    for side in (-1,1):
        def put(x,y,z):return (side*x,y,z)
        def path(q):return [(*put(x,y,z),r) for x,y,z,r in q]
        def press(q,blend=.011):t(path(q),blend)
        m(put(.183,.271,.846),(.119,.117,.138),.031,(.18,.029,-.474*side))
        m(put(.165,.289,.765),(.095,.104,.102),.018)
        m(put(.081,.387,.865),(.133,.124,.081),.019,(-.106,.169*side,-.143*side))
        # Overbite, leading up to a high cheek.
        press([(.019,.483,.831,.028),(.077,.491,.82,.036),(.144,.456,.816,.034),
               (.201,.395,.833,.029),(.219,.351,.867,.023)],.009)
        press([(.01,.48,.695,.027),(.083,.48,.684,.029),(.142,.443,.69,.027),
               (.209,.37,.731,.037),(.224,.332,.781,.027)],.01)
        # Sweep brow up and back like a calligraphic stroke. Protect
        # the underside of the brow by hollowing the orbit before the eye.
        m(put(.149,.348,.974),(.131,.097,.074),.001,(0,-.113*side,-.29*side),cut=True)
        press([(.016,.363,1.021,.042),(.073,.388,1.044,.048),
               (.113,.369,1.086,.048),(.196,.321,1.104,.052),
               (.268,.248,1.104,.042),(.305,.198,1.137,.025)],.019)
        press([(.17,.351,1.048,.034),(.239,.308,1.062,.034),
               (.284,.259,1.03,.026),(.259,.249,1.008,.016)],.009)
        m(put(.151,.333,.969),(.077,.054,.052),.009,(0,-.113*side,-.341*side))
        press([(.065,.369,.96,.013),(.112,.359,.923,.018),
               (.172,.342,.913,.018),(.221,.314,.936,.019),(.241,.287,.969,.012)],.008)
        m(put(.155,.382,.97),(.025,.015,.024),.006,(0,0,-.318*side))
        m(put(.157,.395,.969),(.014,.012,.016),0,(0,0,-.318*side),cut=True)
        press([(.076,.383,.983,.011),(.134,.38,1.011,.019),
               (.192,.356,1.023,.017),(.239,.325,1.01,.011)],.007)
        # The outer ear folds in on itself, just above the left and right volutes.
        press([(.227,.168,.991,.071),(.292,.181,1.016,.064),
               (.357,.151,1.065,.049),(.382,.096,1.012,.051),
               (.368,.078,.964,.042),(.334,.116,.95,.045)],.017)
        m(put(.349,.171,1.007),(.047,.058,.049),0,(0,.017,-.129*side),cut=True)
        # One long cheek tuft, one compact scrolled sideburn.
        press([(.252,.262,.953,.046),(.302,.21,.91,.06),(.333,.112,.855,.058),
               (.332,.086,.791,.049),(.303,.127,.768,.031)],.014)
        press([(.213,.319,.858,.036),(.271,.293,.86,.044),
               (.317,.235,.817,.039),(.332,.185,.74,.031),(.315,.206,.72,.02)])
        m(put(.285,.008,.88),(.077,.117,.134),.021)
        m(put(.268,-.053,.814),(.083,.096,.117),.015)
        t(knot(put(.347,.002,.86),(side,.24,.18),(0,1,0),.119,2.32,side,1.09),.007)
        # Triangular tear plane and crease above the whisker flange.
        incise(path([(.076,.438,.925,.009),(.143,.416,.917,.011),
                     (.192,.387,.894,.015),(.223,.359,.901,.007)]))
        # Coursed mane falling over the occiput and curling at the shoulder.
        press([(.041,.24,1.135,.037),(.063,.111,1.164,.052),
               (.073,-.014,1.135,.052),(.104,-.103,1.067,.049),
               (.151,-.144,.955,.055),(.159,-.166,.88,.047),
               (.127,-.184,.83,.034)],.012)
        press([(.094,.23,1.129,.027),(.141,.158,1.141,.04),
               (.194,.017,1.086,.054),(.211,-.091,.96,.056),(.239,-.086,.88,.034)])
        press([(.21,.213,1.088,.029),(.267,.14,1.078,.047),
               (.288,.018,1.016,.042),(.273,-.043,.919,.031)])
        press([(.017,.076,1.119,.025),(.03,-.065,1.105,.043),
               (.045,-.144,1.012,.041),(.044,-.175,.935,.032)])
        t(knot(put(.209,-.135,.76),(.61*side,-.64,.31),(0,0,1),.086,.38,side,.86),.009)
        t(knot(put(.095,-.176,.83),(.285*side,-.79,.121),(1,0,0),.078,.21,-side,1.05),.007)
    # Deep lip return gives the tongue and canines room in profile.
    m((0,.488,.748),(.18,.172,.069+.009*k),.001,cut=True)
    m((0,.402,.705),(.113,.098,.032),.008)
    incise([(0,.483,.729,.009),(0,.451,.735,.008),(0,.428,.746,.006)])
    # Wide flared nose and curled nostrils.
    m((0,.382,.995),(.056,.067,.122),.017,(.45,0.,0.))
    m((0,.47,.944),(.108,.068,.044),.012)
    for side in (-1,1):
        m((side*.076,.472,.948),(.069,.054,.048),.01,(-.24,0,.21*side))
        m((side*.074,.512,.94),(.034,.031,.022),.001,(-.52,-.33*side,-.16*side),cut=True)
        incise([(side*.03,.54,.943,.009),(side*.065,.533,.945,.012),(side*.092,.52,.964,.009)])
    for side in (-1,1):
        def mirrored(nodes):return [(a*side,b,h,r) for a,b,h,r in nodes]
        t(mirrored([(.007,.506,.918,.028),(.027,.522,.94,.019),(.06,.518,.968,.015),
                    (.093,.499,.984,.013),(.132,.474,.963,.009)]),.004)
        t(mirrored([(.012,.414,1.017,.016),(.037,.431,.99,.019),(.077,.414,.977,.017)]),.006)
    m((0,.519,.919),(.04,.026,.038),.007)
    incise([(0,.531,.895,.01),(0,.507,.867,.013),(0,.515,.839,.011)])


def standing(asset,k):
    centre=V((6.45+k*3.044,-26.258,SEAT))
    label='东石狮' if k>0 else '西石狮'
    c=Clay(.0071)
    crouch(c,k)
    mask(c,k)
    incision(c,k)
    shell=retain(asset,c,label+' · 圆雕',centre,18200,GNEISS,1.48*k)
    base(asset,k,centre,label)
    chisel(asset,k,centre,label,shell)


def base(asset,k,centre,label):
    x,y=centre[:2]
    p=asset.part(label+' · 石座')
    def rim(q,zs,finish):
        rings=[[V((x+u,y+v,z)) for u,v in profile(w,w-.034,corner)] for z,w,corner in zs]
        q.sweep(rings,finish)
    rim(p.m,[(-.754,1.112,.027),(-.627,1.115,.027),(-.595,1.148,.018),(-.475,1.148,.018),
             (-.453,1.089,.021),(-.441,1.089,.019),(-.417,1.014,.031)],PAVILION)
    rim(p.m,[(-.419,1.012,.028),(-.378,.983,.029),(.048,.983,.029),(.063,1.013,.027)],BLOCK)
    rim(p.m,[(.059,1.014,.027),(.093,1.039,.031),(.134,1.141,.024),(.198,1.147,.024),
             (.222,1.114,.018),(.236,1.081,.018)],PAVILION)
    rim(p.m,[(.233,.923,.043),(.263,.937,.037),(.316,.931,.043),(.344,.901,.055)],EDGE)
    plinth_applique(p,k,centre)
    for z,w,t in [(-.487,1.153,.016),(-.411,1.031,.021),(.064,1.048,.019),(.159,1.151,.022),(.287,.938,.013)]:
        rim(p.d,[(z-t*.5,w-.011,.026),(z-t*.24,w,.022),(z+t*.5,w-.009,.024)],CHAMFER)


def pair(asset):
    for k in (-1,1):
        standing(asset,k)


def blade(stock,path,width,finish,normal,*,roll=2,bias=.83):
    """Half round relief. Keep the open underside rooted in solid stone."""
    if len(path)<2:return
    rows=[]
    for j,p in enumerate(path):
        prev=path[j-1] if j else p
        nxt=path[j+1] if j+1<len(path) else p
        travel=((p-prev).normalized()+(nxt-p).normalized()).normalized()
        n=normal[j] if isinstance(normal,list) else normal
        side=n.cross(travel).normalized()
        up=travel.cross(side)
        if up.length<.98:raise ValueError('Blade transverse fold')
        t=j/(len(path)-1)
        w=width*(.25+.75*sin(t*pi)**.66)
        if j and j+1<len(path):
            turn=(p-prev).normalized().angle((nxt-p).normalized())
            w=min(w,min((p-prev).length,(nxt-p).length)*.64/max(turn,.01))
        rows.append([p+side*(w*cos(a*pi/roll))+up*((.62*w+.001)*sin(a*pi/roll)*bias-.003)
                     for a in range(roll+1)])
    stock.sweep(rows,finish,soft=True,caps=0,closed=False)


def curve(points,n):
    """Pass through the marked direction changes with short, soft returns."""
    a=points[:1]+points+points[-1:]
    q=[]
    for p,b,c,d in zip(a,a[1:],a[2:],a[3:]):
        for i in range(n):
            t=i/n
            q.append(b+(c-b)*((3-2*t)*t*t)+(c-p)*(.45*t*(1.-t)**2)+(d-b)*(.45*t*t*(t-1)))
    return q+points[-1:]


def local(q):
    x,f,h=q
    return V((x,-f,h))


def chisel(asset,k,centre,label,shell):
    """Cut marks on the exterior. Work on the fitted shell for close contact."""
    from mathutils.bvhtree import BVHTree
    surface=BVHTree.FromPolygons([v.co for v in shell.data.vertices],
                                 [tuple(p.vertices) for p in shell.data.polygons],all_triangles=True)
    part=asset.part(label+' · 眉眼与刻口')
    hair=asset.part(label+' · 发鬃与尾羽')
    paw=asset.part(label+' · 爪尖与绶带')
    def mark(stock,side,points,up,w,paint,*,repeat=3,roll=2,bias=1.):
        guide=local((up[0]*side,up[1],up[2])).normalized()
        samples=curve([local((x*side,f,h)) for x,f,h in points],repeat)
        line=[]
        normals=[]
        for offset in samples:
            d,n,face,gap=surface.find_nearest(offset)
            if gap>.048:continue
            if n.dot(guide)<.05:n=guide
            if line and (d-line[-1]).length<max(w*.61,.005):continue
            line.append(d)
            normals.append((guide*.45+n*.55).normalized())
        if len(line)<3:return
        # Small faceting on the body should not kink a narrow fillet.
        line=[p if i in (0,len(line)-1) else .74*p+.13*(line[i-1]+line[i+1]) for i,p in enumerate(line)]
        normals=[(n*2.+normals[max(i-1,0)]+normals[min(i+1,len(line)-1)]).normalized() for i,n in enumerate(normals)]
        blade(stock,[centre+p for p in line],w,paint,normals,roll=roll,bias=bias)
    for s in (-1,1):
        def pos(x,f,z):return centre+V((x*s,-f,z))
        # Rounded ends on the canines. Socket the roots into the upper lip.
        rise=.003*s-.008*k
        part.d.spindle(pos(.127,.446,.731+rise),[(0,.007),(.014,.0145),(.052,.023),(.098,.027)],
                       EDGE,count=9,axis=V((.108*s,.104,1.)),caps=1)
        part.d.spindle(pos(.15,.422,.68),[(0,.023),(.052,.016),(.073,.005)],
                       EDGE,count=8,axis=V((.153*s,.132,1.)),caps=2)
        for j in range(2):
            # A shallow arc of broad chiselled incisors. Each root disappears into the lip.
            def edge(h,w,d):
                return [pos(.022+.044*j+s*x,.459-.013*j+y,h-.006*j+.002*s*k) for x,y in profile(w,d,.008)[::-1]]
            part.d.sweep([edge(.784,.034,.031),edge(.791,.041,.043),edge(.844,.046,.051)],EDGE,caps=1)
        # Low relief pupil and brow, in the same material as the carving.
        eyes=V((.273*s,-1.,-.114)).normalized()
        part.d.spindle(pos(.149,.374,.971),[(0,.036),(.012,.033),(.021,.028),(.024,.021),(.022,.015)],
                       FOLD,count=12,axis=eyes,caps=0)
        part.d.spindle(pos(.149,.374,.971)+eyes*.015,[(0,.017),(.008,.014),(.01,.011)],
                       REVEAL,count=10,axis=eyes,caps=2)
        for pts,w,finish in [
            ([(.069,.394,1.004),(.136,.397,1.023),(.186,.368,1.037),(.238,.329,1.031)],.013,EDGE),
            ([(.065,.393,.96),(.119,.37,.923),(.179,.357,.915),(.227,.328,.947)],.01,FOLD),
            ([(.025,.407,1.043),(.115,.41,1.098),(.202,.357,1.14),(.298,.23,1.15)],.016,EDGE),
            ([(.106,.402,1.052),(.186,.362,1.086),(.235,.329,1.085),(.271,.283,1.11)],.011,FOLD),
            ([(.038,.513,.898),(.114,.492,.899),(.143,.474,.861),(.126,.49,.837),(.1,.503,.865)],.012,EDGE),
            ([(.035,.485,.661),(.095,.453,.653),(.166,.403,.672),(.2,.359,.707)],.014,FOLD)]:
            mark(part.f,s,pts,(.35,1.,.1),w,finish)
        # Curls under the ear, then the sideburn sweeping back into the neck.
        mark(hair.d,s,[(.274,.302,.875),(.321,.269,.828),(.339,.222,.775),(.32,.223,.726)],
             (.93,.5,.07),.017,EDGE)
        mark(hair.f,s,[(.298,.208,1.042),(.342,.199,1.093),(.406,.132,1.052),(.399,.099,.979)],
             (.81,.56,.15),.013,EDGE)
        mark(hair.f,s,[(.284,.282,.95),(.321,.238,.906),(.37,.149,.867),(.366,.12,.795),(.335,.124,.773)],
             (.81,.56,.12),.012,FOLD)
        mark(hair.d,s,[(.349,.072,.974),(.379,.099,.924),(.394,.083,.808),(.367,-.001,.742),
                       (.357,-.09,.784),(.368,-.107,.884),(.388,-.057,.909),(.386,.008,.859)],
             (1.,0.,.02),.018,EDGE,roll=3)
        # Each flow has an individual twist and pressure over the cranium.
        for pts,w,paint,normal in [
            ([(.06,.209,1.182),(.087,.106,1.212),(.094,-.031,1.179),(.121,-.128,1.094),
              (.139,-.184,.979),(.178,-.205,.893),(.152,-.208,.853)],.018,EDGE,(.3,-.76,.82)),
            ([(.047,.148,1.202),(.045,.061,1.2),(.062,-.065,1.151),(.083,-.129,1.073)],
             .012,FOLD,(.15,-.6,1)),
            ([(.104,.219,1.151),(.163,.147,1.179),(.215,.008,1.127),(.245,-.118,1.001),
              (.231,-.131,.913)],.014,EDGE,(.68,-.76,.69)),
            ([(.19,.194,1.111),(.265,.12,1.121),(.316,-.003,1.047),(.297,-.061,.981)],
             .013,FOLD,(.67,-.51,.83)),
            ([(.039,-.039,1.157),(.043,-.129,1.086),(.034,-.177,1.007),(.056,-.2,.935)],
             .014,EDGE,(0,-1,.38)),
            ([(.146,-.185,.801),(.109,-.211,.763),(.034,-.221,.799),(.04,-.211,.882),(.076,-.212,.866)],
             .015,FOLD,(.26,-1.,.31))]:
            mark(hair.f,s,pts,normal,w,paint,roll=3)
        # Under the shoulder, the carving changes direction over the folded leg.
        mark(hair.d,s,[(.348,.012,.382),(.377,-.093,.318),(.378,-.197,.258),
                       (.343,-.296,.199),(.331,-.308,.14)],(1.,-.163,.12),.022,EDGE,roll=3)
        mark(hair.f,s,[(.308,.075,.645),(.369,.03,.607),(.354,-.042,.53),(.334,-.074,.48)],
             (1.,.06,.17),.014,FOLD)
        mark(paw.d,s,[(.051,.365,.54),(.124,.322,.561),(.226,.286,.616),(.341,.216,.665),(.376,.081,.693)],
             (.71,1.,0),.016,EDGE,roll=3)
        for j in (-1.5,-.5,.5,1.5):
            raised=s==k
            x=(.209 if raised else .197)+j*.061
            z=.417-.019*abs(j)-.011*j if raised else .077-.007*j
            reach=(.462-.016*j*j if raised else .459-.014*j*j)
            ends=([(x,reach+.029,z+.016),(x+j*.003,reach+.049,z-.015),(x+j*.006,reach+.053,z-.043),
                   (x+j*.007,reach+.05,z-.069)] if raised else
                  [(x,reach-.004,z+.04),(x+j*.003,reach+.028,z+.012),(x+j*.008,reach+.038,z-.017),
                   (x+j*.009,reach+.033,z-.045)])
            mark(paw.d,s,ends,(.07*j,1.,.15),.019,EDGE,repeat=2,roll=4)
    for pts,w,finish in [
        ([(.094,-.527,.301),(.176,-.561,.484),(.204,-.522,.643),(.193,-.462,.741),(.139,-.372,.81)],.017,EDGE),
        ([(.081,-.538,.413),(.035,-.564,.5),(.007,-.539,.573),(.046,-.479,.671),(.095,-.427,.751)],.013,EDGE),
        ([(.158,-.517,.366),(.226,-.531,.471),(.226,-.502,.592),(.225,-.456,.682)],.015,FOLD),
        ([(.048,-.439,.612),(.019,-.448,.682),(-.049,-.379,.757),(.008,-.34,.78)],.014,FOLD)]:
        mark(hair.f,k,pts,(.37,-1.,.16),w,finish,roll=3)
    # Relief band around the bell, flared bead, loop and split.
    bell=centre+local((0,.331,.418))
    paw.d.spindle(bell,[(-.024,.075),(-.017,.085),(-.004,.087),(.003,.08)],EDGE,count=16,caps=0)
    paw.f.spindle(bell+V((0,-.057,-.035)),[(0,.014),(.015,.012),(.018,.009)],REVEAL,axis=-Y,count=8,caps=2)
    paw.d.spindle(centre+local((0,.39,.54)),[(0,.037),(.015,.033),(.022,.024),(.024,.01)],EDGE,axis=-Y,count=10)
    # A raised rosette and two passes of the cord folded round the captured ball.
    mark(paw.d,k,[(.284,.433,.351),(.311,.423,.286),(.323,.422,.169),(.348,.433,.112),
                  (.303,.456,.061)],(.461,1.,0.),.018,EDGE,repeat=3,roll=3)
    for j in range(6):
        a=j*tau/6+.089*k
        arm=[]
        for u,v in ((.019,0),(.061,-.019),(.107,-.016),(.126,.018),(.104,.042),(.081,.031)):
            x=u*cos(a)-v*sin(a)
            h=u*sin(a)+v*cos(a)
            f=.309+.164*max(0,1-(x/.176)**2-(h/.17)**2)**.5
            arm.append((.19+x,f,.205+h))
        mark(paw.d,k,arm,(.042,1.,-.18),.013,EDGE,repeat=2,roll=3)
    paw.d.spindle(centre+local((.19*k,.451,.204)),[(0,.038),(.019,.04),(.031,.027),(.036,.014)],
                  FOLD,axis=-Y,count=12,caps=2)


def plinth_applique(p,k,centre):
    """Cloud scrolls on the front, restrained panels on the two returns."""
    foot=V((centre.x,centre.y,-.161))
    for orient in (X,Y,-Y,-X):
        b=Bay(foot,orient)
        a=.435 if abs(orient.x)>.8 else .416
        t=.4745 if abs(orient.x)>.8 else .4915
        r=.156
        # Apron has a narrow lip and an inset, chamfered field.
        contour=profile(2*a,2*r,.061)
        def edge(band,depth):
            return [b(x*(1+band/a),t+depth,z*(1+band/r)) for x,z in contour]
        outer=edge(.017,-.005)
        top=edge(.008,.014)
        inner=edge(-.012,.014)
        footline=edge(-.019,-.005)
        for first,second,finish in ((footline,inner,EDGE),(inner,top,PAVILION),(top,outer,BLOCK)):
            p.d.patch([first+[first[0]],second+[second[0]]],finish,flip=True)
        if orient!=X:continue
        b0=b(0,t,.0)
        p.d.spindle(b0,[(-.006,.093),(.007,.088),(.011,.07),(.017,.066),(.021,.05),(.026,.047)],PAVILION,
                    axis=b.n,count=16,caps=2)
        p.f.spindle(b0,[(.024,.025),(.035,.018),(.037,.011)],EDGE,axis=b.n,count=10,caps=2)
        for side in (-1,1):
            def leaves(points,w,finish):
                rows=curve([b(x*side,t,h) for x,h in points],3)
                blade(p.d,rows,w,finish,b.n,roll=4,bias=1.04)
            # Two offset scrolls with a downward return and one trailing leaf.
            leaves([(.061,-.083),(.118,-.06),(.174,.011),(.249,.06),(.299,.04),
                    (.296,-.024),(.24,-.037),(.214,-.008),(.24,.014)],.028,PAVILION)
            leaves([(.124,-.096),(.193,-.082),(.278,-.09),(.34,-.054),
                    (.354,.019),(.328,.066),(.279,.087)],.017,EDGE)
            leaves([(.184,.054),(.146,.099),(.099,.08),(.108,.034),(.134,.048)],.016,EDGE)
            leaves([(.31,-.083),(.372,-.064),(.392,.012),(.381,.069)],.013,PAVILION)
            for j in range(3):
                a=(j+.55*k)*tau/6
                x=.037*cos(a)*side
                z=.037*sin(a)*side
                p.f.spindle(b0+b.u*x+Z*z,[(.019,.013),(.03,.011),(.032,.007)],BLOCK,axis=b.n,count=7,caps=2)


def incision(c,k):
    """Secondary gouges applied to the clay prior to fitting the game shell."""
    for s in (-1,1):
        def cut(points):
            c.skim([(x*s,y,h,r) for x,y,h,r in points])
        # Muzzle, outer lip, and the angular break at the temple.
        cut([(.085,.447,.903,.007),(.139,.473,.892,.009),(.176,.438,.867,.008)])
        cut([(.058,.479,.668,.006),(.118,.433,.662,.009),(.161,.408,.681,.009),
             (.213,.382,.721,.008)])
        cut([(.261,.298,.927,.009),(.294,.272,.885,.011),(.333,.229,.848,.009)])
        cut([(.287,.228,.975,.007),(.325,.226,.921,.01),(.355,.182,.883,.009)])
        # Compressed hind sole, the heel line, and weight-bearing calf.
        cut([(.285,.048,.12,.009),(.323,.001,.134,.011),(.343,-.097,.151,.015),
             (.351,-.192,.138,.014),(.302,-.368,.121,.008)])
        cut([(.316,.079,.328,.008),(.352,.022,.277,.011),(.366,-.112,.234,.012),
             (.341,-.211,.184,.009)])
        cut([(.335,-.164,.488,.013),(.347,-.227,.442,.013),(.334,-.283,.397,.008)])
        cut([(.369,.037,.583,.011),(.362,.059,.532,.013),(.341,.081,.465,.011)])
        # A cut follows the streamed mane instead of radial curls.
        cut([(.057,.183,1.202,.008),(.072,.097,1.212,.011),(.081,-.012,1.187,.011),
             (.092,-.087,1.145,.011),(.106,-.157,1.066,.009),(.113,-.171,.989,.006)])
        cut([(.185,.128,1.146,.006),(.215,.062,1.117,.012),(.238,-.033,1.061,.012),
             (.254,-.085,1.001,.01),(.251,-.114,.943,.008)])
        cut([(.31,.071,1.058,.008),(.32,.023,1.023,.009),(.315,-.027,.984,.007)])
        # Give the ear a closed, dished return below the rim.
        c.mass((s*.349,.097,.99),(.041,.024,.049),.008)
        c.mass((s*.355,.167,1.013),(.045,.053,.053),0.,cut=True)
    # The outside of the plume rolls forward. The inside folds into the spine.
    c.stroke([(k*x,f,z,r) for x,f,z,r in [
        (.194,-.43,.41,.045),(.243,-.45,.496,.036),(.239,-.412,.601,.043),(.211,-.382,.654,.019)]],.009)
    c.stroke([(k*x,f,z,r) for x,f,z,r in [
        (.019,-.429,.456,.032),(-.054,-.455,.538,.045),(-.064,-.369,.638,.041),
        (-.009,-.335,.688,.023)]],.011)
    c.skim([(k*x,f,z,r) for x,f,z,r in [
        (.105,-.548,.407,.012),(.131,-.555,.497,.014),(.151,-.53,.608,.011),(.133,-.493,.665,.009)]])
    # Open the tail return with a narrow, raked tool. Leave substantial
    # bridges of stone across the tip, the lower root and both edges.
    c.mass((.041*k,-.363,.562),(.424,.047,.124),0.,(.252,.026*k,-.083*k),cut=True)

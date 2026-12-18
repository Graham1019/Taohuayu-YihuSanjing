"""The modern, low hipped tea house on Jiuyao. No changes to the hill or lookout."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

from math import pi,cos,sin,hypot
from random import Random
from atelier import *

LOCATION=Datum(metric(120.13634815,30.223045725),(.99696786,.0778145),179.193)
W,D=3.205,2.695
EAVE,RISE=6.31,1.42
HALF_WIDTH,HALF_DEPTH=4.086,3.693
# Dimensions of individual courses and hinges are adjustable interpretations.
PITCH=.203
SIDING=[Finish(f'Smoked cedar {j+1} | 熏杉挂板',c,WOOD,.56)
        for j,c in enumerate((0x65574D,0x594F49,0x62544D,0x635650,0x69594D,0x60504A))]
POST=Finish('Chestnut | 褐色廊柱',0x704D39,WOOD,.48)
BEAM=Finish('Stained larch | 深漆梁',0x674538,WOOD,.48)
SPAR=Finish('Frames | 茶色窗芯',0x89563B,WOOD,.49)
ROUGH=Finish('Cedar | 背板',0x483D39,WOOD,.69)
PAINT=Finish('Stone white | 浅色套口',0xDED4BC,LIME,.68)
PARCHMENT=Finish('Screen | 卷帘',0x8C775D,WINDOW,.73,.118)
BLUE=Finish('Teal glaze | 青釉',0x5A877D,CLAY,.37)
MILK=Finish('Rice white | 米白瓷',0xE2D7B9,CLAY,.34)
SILVER=Finish('Dull metal | 水切',0x757572,BRONZE,.44)
DARK=Finish('Gunmetal | 雨槽',0x514F49,BRONZE,.44)
PLAQUE=Finish('Mahogany | 匾底',0x80492F,LACQUER,.46)
GLINT=Finish('Recessed lamp | 廊内藏灯',0xFFCF99,LANTERN,.63)
FACETS=[Finish(f'Pan {j} | 灰瓦',c,TILE,.48)
        for j,c in enumerate((0x515757,0x454B4D,0x4A4F4E,0x545958,0x5C6260))]


def roof(asset):
    """Single unambiguous face at each short end. Long sides meet at a shared ridge."""
    r=Random(16941)
    b=asset.part('屋架 · 檩与天花')
    b.s.block((0,0,EAVE-.127),(2*HALF_WIDTH,2*HALF_DEPTH,.185),BEAM,edge=.014)
    b.m.block((0,0,EAVE-.197),(2*HALF_WIDTH+.015,2*HALF_DEPTH+.015,.099),PAINT,edge=.011)
    for k,(cardinal,axis) in enumerate(FACADES):
        q=asset.part('屋面 · '+cardinal+'坡 · 找平与封檐')
        bands=asset.part('屋面 · '+cardinal+'坡 · 仰瓦与合缝')
        lips=asset.part('屋面 · '+cardinal+'坡 · 滴口与水切')
        row=Bay(Z*EAVE,axis)
        run=HALF_DEPTH
        span,depth=(HALF_DEPTH,HALF_WIDTH) if k%2 else (HALF_WIDTH,HALF_DEPTH)
        top=span-run
        def at(x,d,h=0.):
            return row(x,depth-d,d*RISE/run+h)
        xy=[(-span,0),(span,0),(top,run)]
        if top>0:xy.append((-top,run))
        # Count three vertices at a hip end, with no coincident fourth corner.
        slope=hypot(RISE,run)/run
        q.s.face(tuple(q.s.ring([at(x,d) for x,d in xy])),[(slope*d,x) for x,d in xy],PAN)
        row.bar(q.s,0,depth-.035,-.053,2*span,.095,.169,DARK,edge=.008,caps=0)
        row.bar(q.m,0,depth+.012,-.137,2*span+.021,.048,.025,SILVER,edge=.005,caps=0)
        row.bar(lips.d,0,depth+.017,-.043,2*span-.012,.033,.034,TILE_LIP,edge=.005,caps=0)
        # Concrete soffit, divided by tongue-and-groove boards.
        row.bar(b.d,0,depth-.121,-.245,2*span-.265,.057,.043,BEAM,edge=.006,caps=0)
        for i in range(4):
            inward=.205+i*.159
            row.bar(b.d,0,depth-inward,-.246,2*(span-inward),.153,.018,PAINT,caps=0,edge=.003)
        # Flow follows the fall of the pitch. At the arris the outside
        # channels stop earlier and the top course is cut to the hip.
        count=round(2*span/PITCH)
        step=2*span/count
        for j in range(count):
            x=(j+.5)*step-span
            cut=min(run,span-abs(x))
            h=r.uniform(.001,.004)
            a=at(x,-.052,h)
            p=at(x,cut-.016,h)
            tone=r.choice(FACETS)
            roll(bands.d,a,p,.039,tone,side=axis,res=6,tex=(r.uniform(0,.8),.037))
            slope_axis=(p-a).normalized()
            # The drip is perpendicular to the individual tile rather than the horizon.
            lips.f.spindle(a+slope_axis.cross(axis).normalized()*.003,[(-.009,.038),(.003,.046),(.025,.039)],tone,
                           axis=slope_axis,count=9,angle=.18)
            if j+1<count:
                cx=x+step*.5
                stop=min(run,span-abs(cx))
                left,right=cx-step*.40,cx+step*.40
                # A shallow concave pan rises towards the seams.
                def cross_section(d):
                    return [at(left,min(d,span-abs(left)-.009),.025),
                            at(cx,min(d,stop-.009),.008),
                            at(right,min(d,span-abs(right)-.009),.025)]
                bands.d.patch([cross_section(-.044),cross_section(stop+.15)],r.choice(FACETS),soft=True)
                lips.f.carved([at(left,-.044,.024),at(cx,-.044,.008),at(right,-.044,.024),
                               at(cx+.037,-.044,-.017),at(cx,-.044,-.034),at(cx-.037,-.044,-.017)],
                              row.n,.026,tone)
            if cut>.58:
                n=max(1,round(cut/.392))
                for i in range(1,n):
                    d=cut*i/n
                    roll(bands.f,at(x,d-.006,h),at(x,d+.012,h),.0425,tone,side=axis,res=5)
        # Cast-metal ridge resting on matching outer edges of the adjacent faces.
        a,b0=at(span+.035,-.035,.018),at(top,run,.018)
        roll(q.m,a,b0,.089,FACETS[0],res=9)
        for i in range(12):
            u=i/12
            roll(q.d,a.lerp(b0,u),a.lerp(b0,u+.006),.094,FACETS[3],res=8)
        # Small rainwater channels end in individual downpipes at the back.
        if k!=1:
            row.bar(lips.m,0,depth+.064,-.123,2*span-.084,.117,.033,DARK,edge=.007)
            row.bar(lips.d,0,depth+.119,-.08,2*span-.067,.021,.101,DARK,edge=.005)
            for j in range(-4,5):
                row.bar(lips.f,j*(span/4.5),depth+.066,-.147,.038,.169,.028,IRON,direction=1)
        if k in (0,2):
            stand=depth-D
            x=-span+.947 if k==0 else span-.947
            run_pipe=[row(x,depth+.058,-.135),row(x,depth+.058,-.259),
                      row(x,depth-.083,-.365),row(x,D+.153,-.462),row(x,D+.131,-.631),
                      row(x,D+.131,-EAVE+.209),row(x,D+.265,-EAVE+.119)]
            for p0,p1 in zip(run_pipe,run_pipe[1:]):
                lips.d.pipe(p0,p1,.041,DARK,count=9,caps=0)
            for z in (1.05,2.9,4.55):
                lips.f.spindle(row(x,D+.131,z-EAVE),[(-.025,.048),(.021,.048)],SILVER,count=10)
                row.bar(lips.f,x,D+.073,z-EAVE,.026,.109,.034,IRON,direction=1)
    spine=asset.part('屋面 · 正脊盖与收口')
    delta=HALF_WIDTH-HALF_DEPTH
    z=EAVE+RISE+.029
    roll(spine.m,V((-delta-.054,0,z)),V((delta+.054,0,z)),.104,FACETS[1],res=12)
    for x in (-delta,0,delta):
        roll(spine.d,V((x-.018,0,z)),V((x+.018,0,z)),.108,FACETS[3],res=10)
    asset.cover.roof(V(),HALF_WIDTH*2,HALF_DEPTH*2,EAVE+RISE*.295)


def frame(part,row,width,z0,z1,*,door=False,upper=False,shade=False):
    """Mortised exterior trim, recessed reveal and projecting sill."""
    mid=(z0+z1)*.5
    h=z1-z0
    paint=BEAM if door else PAINT
    t=.103 if door else .088
    for k in (-1,1):
        row.bar(part.m,k*(width*.5-t*.5),-.013,mid,t,.255,h,paint,direction=2,edge=.008)
        row.bar(part.d,k*(width*.5-.013),.097,mid,.024,.061,h+.031,SPAR if door else CHALK,direction=2,edge=.005)
    row.bar(part.m,0,-.008,z1-.043,width-2*t,.236,.086,paint,edge=.007,caps=0)
    row.bar(part.d,0,.089,z1-.008,width+.053,.105,.033,SILVER if upper else BEAM,edge=.004)
    if door:
        row.bar(part.m,0,.007,z0+.024,width-2*t,.264,.047,PIER,edge=.006,caps=0)
        # Sliding doors stack outside the clear part of the passage.
        for k in (-1,1):
            x=k*(width*.5+.081)
            row.bar(part.m,x,-.163,mid,.291,.055,h-.045,POST,edge=.009,direction=2)
            row.bar(part.d,x-k*.118,-.141,mid,.042,.072,h-.069,SPAR,edge=.004,direction=2)
            row.bar(part.f,x-k*.082,-.205,z0+.998,.041,.041,.233,BRASS,edge=.006,direction=2)
        return
    row.bar(part.m,0,.019,z0+.039,width+.041,.304,.082,paint,edge=.009)
    row.bar(part.d,0,.112,z0+.012,width+.062,.171,.038,SILVER,edge=.004)
    for k in (-1.,1.):
        x=k*(width*.5-t-.032)
        row.bar(part.m,x,-.002,mid,.062,.093,h-.144,SPAR,direction=2,edge=.004)
        row.bar(part.d,x-k*.031,.018,mid,.021,.038,h-.182,POST,direction=2,edge=.003)
    clear=width-2*t-.118
    row.bar(part.m,0,-.009,mid,.057,.108,h-.188,SPAR,direction=2,edge=.006)
    for z in (z0+.111,z1-.123,z1-.339):
        row.bar(part.d,0,-.001,z,clear,.084,.051,POST,edge=.004,caps=0)
    for s in (-1.,1.):
        row.bar(part.f,s*.037,.034,mid-.106,.023,.041,.151,BRASS,edge=.004,direction=2)
        row.bar(part.d,s*(clear*.5-.113),-.014,mid-.103,.022,.038,h-.471,SPAR,direction=2)
    if shade:
        # Woven blinds stay behind the opening; the raised side still gives parallax.
        row.bar(part.m,0,-.112,z1-.192,clear+.107,.024,.226,PARCHMENT)
        row.bar(part.d,0,-.132,z1-.296,clear+.104,.039,.038,SPAR,edge=.005)
        length=.62 if upper else .77
        row.bar(part.m,-clear*.251,-.109,z1-.304-length*.5,clear*.49,.028,length,PARCHMENT,direction=2)
        row.bar(part.d,-clear*.251,-.114,z1-.297-length,clear*.508,.037,.037,SPAR,edge=.005)
        for j in range(6):
            row.bar(part.f,-clear*.251,-.091,z1-.36-j*length*.159,clear*.49,.012,.009,ELM)


def siding(asset,cardinal,row,half,slot,level,upper,rng):
    skin=asset.part(cardinal+' · '+('楼上' if upper else '楼下')+' · 挂板与内衬')
    windows=asset.part(cardinal+' · '+('楼上' if upper else '楼下')+' · 窗扇与门套')
    # Split each wall between the actual reveals. Leave no hidden solid box.
    bottom,top=level,level+(3.03 if upper else 2.984)
    openings=[]
    for j in (-1,0,1):
        x=j*half*.617
        door=j==0 and ((not upper and cardinal in ('东','北')) or (upper and cardinal=='东'))
        width=(1.69 if cardinal=='东' else 1.615) if door else (half*.467+.122)
        if j and cardinal in ('东','北'):width-=.032
        z0=level if door else level+.704
        z1=level+(2.45 if door else 2.452)
        openings.append((x-width*.5,x+width*.5,z0,z1,door))
        frame(windows,row.move(x),width,z0,z1,door=door,upper=upper,shade=upper or (j+k_offset(cardinal))%3==1)
    def field(l,r,z0,z1):
        if r-l<.007 or z1-z0<.006:return
        cx=(l+r)*.5
        row.bar(skin.s,cx,-.078,(z0+z1)*.5,r-l,.153,z1-z0,ROUGH,caps=0,direction=2 if z1-z0>r-l else 0)
        row.bar(skin.m,cx,-.153,(z0+z1)*.5,r-l,.019,z1-z0,WARMWHITE,caps=0)
    last=-half+.061
    for l,r,z0,z1,door in openings:
        field(last,l,bottom,top)
        field(l,r,bottom,z0)
        field(l,r,z1,top)
        last=r
    field(last,half-.061,bottom,top)
    for j in range(18):
        z0=bottom+(top-bottom)*(j/18)
        z1=bottom+(top-bottom)*((j+1)/18)
        breaks=sorted({z0,z1,*[z for _,_,a,b,_ in openings for z in (a,b) if z0+.001<z<z1-.001]})
        tint=rng.choice(SIDING)
        for h0,h1 in zip(breaks,breaks[1:]):
            if h1-h0<.009:continue
            last=-half+.059
            middle=(h0+h1)*.5
            gaps=[(l,r) for l,r,a,b,_ in openings if a<middle<b]
            for l,r in gaps+[(half-.059,half-.059)]:
                if l-last>.012:
                    row.bar(skin.d,(l+last)*.5,.016,middle,l-last,.044,h1-h0-.007,tint,edge=.006,
                            caps=0,tex=(last+.3*j,.13*(j%9)))
                last=r
    for x in (-half+.103,half-.103):
        row.bar(skin.m,x,-.181,(bottom+top)*.5,.068,.057,top-bottom,POST,direction=2,edge=.006)
    # Continuous structural rails and exterior battens.
    row.bar(skin.s,0,-.014,top-.045,2*half-.115,.236,.099,POST,edge=.008,caps=0)
    if not upper:
        if cardinal in ('东','北'):
            asset.cover.wall(row(-half),row(-slot),.144,0,6.1)
            asset.cover.wall(row(slot),row(half),.144,0,6.1)
        else:
            asset.cover.wall(row(-half),row(half),.144,0,6.1)


def k_offset(cardinal):
    return {'南':1,'北':2,'东':0,'西':1}[cardinal]


def porch(asset):
    root=Bay(X*W,Y)
    deck=asset.part('东门 · 短廊与承托')
    panels=asset.part('东门 · 栏扇与柱础')
    header=asset.part('东门 · 匾额边框与灯罩')
    root.bar(deck.s,0,.709,2.986,5.50,1.435,.237,BEAM,edge=.012)
    root.bar(deck.m,0,1.414,3.003,5.56,.122,.208,POST,edge=.012)
    for j in range(8):
        root.bar(deck.d,0,.123+j*.161,3.101,5.475,.151,.032,SPAR,edge=.004)
    for j in range(13):
        root.bar(deck.d,(j-6)*.413,.696,2.831,.085,1.352,.127,BEAM,edge=.007,direction=1)
    root.bar(deck.m,0,1.258,2.784,5.356,.147,.189,SPAR,edge=.013)
    asset.cover.roof(X*(W+.709),1.436,5.50,2.967)
    # Raised characters remain in the existing program. Their origin is marked in collection 90.
    asset.mark('原立体匾字定位',root(0,1.484,2.507))
    root.bar(header.m,0,1.412,2.507,2.649,.139,.785,PLAQUE,edge=.015)
    for s in (-1,1):
        root.bar(header.d,s*1.292,1.491,2.507,.052,.055,.798,BEAM,edge=.005,direction=2)
        root.bar(header.d,0,1.494,2.507+s*.379,2.536,.053,.039,BEAM,edge=.005,caps=0)
        root.bar(header.f,s*1.255,1.487,2.507,.011,.021,.723,BRASS,direction=2)
        root.bar(header.f,0,1.489,2.507+s*.346,2.509,.018,.012,BRASS,caps=0)
        root.bar(header.m,s*.969,1.319,2.789,.079,.127,.296,IRON,direction=2,edge=.006)
        post=root(s*1.647,1.249)
        panels.s.spindle(post,[(.003,.204),(.057,.214),(.079,.212),(.102,.18),(.157,.159),(.172,.162)],PIER,count=12)
        panels.s.spindle(post,[(.169,.138),(2.691,.129),(2.745,.139)],POST,count=16,caps=0)
        panels.m.spindle(post,[(.168,.139),(.21,.146),(.233,.141)],BRASS,count=14)
        panels.d.spindle(post,[(2.556,.138),(2.599,.16),(2.662,.16),(2.704,.185)],BEAM,count=14)
        asset.cover.wall(post,post,.142,0,2.905)
        leaf=root.move(s*1.193,1.223)
        asset.cover.wall(leaf(-.416),leaf(.416),.067,0,1.44)
        leaf.bar(panels.s,0,0,.481,.807,.077,.663,BEAM,edge=.009)
        for side in (-1.,1.):
            leaf.bar(panels.d,0,.044*side,.481,.679,.038,.547,POST,edge=.009)
            leaf.bar(panels.m,side*.366,0,.745,.088,.126,1.418,SPAR,direction=2,edge=.006)
        for z in (.131,.82,1.404):
            leaf.bar(panels.m,0,0,z,.759,.139,.066,SPAR,edge=.007,caps=0)
        for j in (-1,0,1):
            leaf.bar(panels.d,j*.161,0,1.106,.038,.061,.524,POST,direction=2,edge=.003,caps=0)
        for j in range(4):
            leaf.bar(panels.d,(j-1.5)*.16,0,1.031+(j%2)*.144,.128,.052,.037,SPAR,caps=0)
        # Keep the raised wing visually tied to the round porch post.
        for z in (.302,1.286):
            leaf.bar(panels.d,s*.342,.079,z,.169,.028,.057,IRON,edge=.006)
            panels.f.spindle(leaf(s*.423,.076,z),[(-.049,.016),(-.039,.024),(.039,.024),(.046,.017)],BRASS,count=9)
            for u in (.29,.358):
                panels.f.pipe(leaf(s*u,.084,z),leaf(s*u,.099,z),.013,BRASS,count=7,caps=2)
        for z in (.224,.733):
            leaf.bar(panels.d,0,.065,z,.619,.019,.021,SPAR,edge=.003)
        for j in (-1.,1.):
            leaf.bar(panels.d,j*.305,.065,.479,.021,.018,.479,SPAR,direction=2,edge=.003)
        downwash(header,root,s*1.017,.686,2.837,.369)
    for row,width in ((root.move(0,1.364),5.375),(root.move(-2.652,.703).angle(-pi/2),1.256),
                      (root.move(2.652,.703).angle(pi/2),1.256)):
        for h in (3.224,4.089):
            row.bar(deck.m,0,0,h,width,.126,.107,SPAR,edge=.008)
        n=max(4,round(width/.191))
        for i in range(n):
            x=(i+.5)*width/n-width*.5
            row.bar(deck.d,x,0,3.651,.061,.075,.818,POST,direction=2,edge=.006,caps=0)
        if width>4:
            for x in (-2.621,-.914,.914,2.621):
                row.bar(deck.s,x,0,3.635,.137,.142,1.11,BEAM,direction=2,edge=.009)
                row.bar(deck.d,x,0,4.196,.163,.177,.041,BRASS,edge=.007)


def interior(asset):
    p=asset.part('室内 · 层板与临窗长案')
    p.s.block((0,0,3.035),(2*W-.098,2*D-.098,.137),POST,edge=.008)
    p.s.block((0,0,6.11),(2*W-.046,2*D-.046,.13),BEAM)
    for j in range(25):
        p.m.block((0,(j-12)*.201,.009),(6.11,.196,.028),ELM if j%5==2 else RAIL,edge=.003,
                  tex=(j*.466,.255*(j%4)))
    for k in (-1,1):
        for s in (-1,1):
            pt=X*(W-.049)*k+Y*(D-.043)*s
            p.s.block(pt+Z*3.041,(.207,.201,6.083),POST,edge=.008,axis=2)
            p.m.block(pt+Z*.087,(.239,.238,.166),PIER,edge=.009)
    for z in (2.875,5.951):
        for k in (-1.,1.):
            p.m.block((k*1.45,0,z),(.146,5.205,.187),SPAR,edge=.008)
            light=asset.part('室内 · 梁侧罩灯')
            downwash(light,Bay(X*(1.45*k),Y),0,0,z-.103,.711)
    # A narrow counter avoids the through line from east to the north deck.
    p.m.block((-2.21,-.117,.81),(.582,3.247,.092),RAIL,edge=.009)
    asset.cover.wall(V((-2.21,-1.434,0)),V((-2.21,1.211,0)),.295,0,.846)
    # Cross rails, keyed drawers and three different shapes of ceramic.
    p.d.block((-1.946,-.117,.716),(.041,3.101,.118),BEAM,edge=.005)
    for ij in range(4):
        vc=-.117+(ij-1.5)*.668
        p.d.block((-1.918,vc,.723),(.029,.629,.112),POST,edge=.005)
        p.f.block((-1.898,vc,.707),(.021,.109,.023),BRASS,edge=.003)
    for k in (-1,1):
        p.m.block((-2.21,-.117+k*1.352,.391),(.512,.129,.765),POST,edge=.012)
        for j in (0,1):
            base=V((-2.247+j*.189,-.104+k*1.273,.856))
            if j:
                p.f.spindle(base,[(0,.037),(.006,.039),(.022,.041),(.048,.053),(.061,.056),(.062,.051),
                                  (.028,.039),(.014,.031)],MILK,count=18)
            else:
                mass=[(0,.039),(.009,.042),(.017,.034),(.034,.061),(.091,.073),(.137,.063),
                      (.155,.04),(.161,.043),(.169,.037),(.172,.026)]
                if k<0:mass=[(t*1.36,r*.873) for t,r in mass]
                p.d.spindle(base,mass,BLUE if k>0 else MILK,count=18)
                z=mass[-1][0]
                p.f.spindle(base+Z*z,[(-.003,.031),(.008,.041),(.015,.036),(.022,.013),(.037,.016)],BRASS,count=14)
    p.d.block((-2.221,.095,.876),(.412,.545,.042),BEAM,edge=.007)
    for j in range(3):
        base=V((-2.221+j*.009,.093-j*.011,.904+j*.032))
        p.f.block(base,(.302,.394,.027),WARMWHITE,edge=.003)
        p.f.block(base+Z*.014,(.306,.399,.004),SILL if j==2 else RAIL)
        p.f.block(base-Y*.196,(.307,.011,.031),SILL if j==2 else RAIL,edge=.002)
    # A small slip on the cover is intentionally unlettered.
    p.f.block((-2.20,.186,1.002),(.214,.064,.003),WARMWHITE)
    p.d.block((-2.245,-.769,.873),(.355,.49,.034),ELM,edge=.006)
    for j in range(2):
        p.f.spindle(V((-2.245,-.867+j*.212,.889)),[(0,.039),(.012,.053),(.067,.075),(.084,.073),
                    (.081,.068),(.027,.054),(.015,.04)],BLUE if j else MILK,count=20)


def make():
    asset=Building('jiuyao','九曜阁 · 山顶茶舍',LOCATION,shots=('peak-teaFront','peak-porch','hip-over','hip-front','hip-back'))
    rng=Random(1041)
    for n,(cardinal,axis) in enumerate(FACADES):
        w,d=(D,W) if n%2 else (W,D)
        row=Bay(V(),axis).move(0,d)
        for level in (0,3.103):
            siding(asset,cardinal,row,w,.742 if cardinal=='东' else .706,level,level>0,rng)
    paving=asset.part('外台 · 迎客踏步与侧沟')
    # Unoccupied shoulders of the existing platform; leave the wooden deck to West.
    for sy in (-1.,1.):
        for j in range(14):
            y=-5.116+j*.557
            for i in range(2):
                paving.d.block((sy*(3.674+.782*i),y,-.021),(.777,.552,.065),rng.choice(PAVERS),edge=.004,
                               tex=(rng.uniform(-1,1),rng.uniform(-1,1)))
        for j in range(11):
            paving.m.block((sy*4.775,-5.035+j*.70,-.026),(.177,.686,.078),PIER,edge=.005)
        for k in (-1.,1.):
            x=sy*4.775
            y=k*.521-3.19
            paving.d.block((x,y,.016),(.151,.385,.019),DARK,edge=.005)
            for i in range(6):
                paving.f.block((x,y+(i-2.5)*.058,.029),(.143,.018,.026),SILVER,edge=.003)
    for j in range(4):
        for i in range(7):
            paving.d.block(((i-3)*.934,-3.044-j*.673,-.022),(.926,.664,.065),rng.choice(PAVERS),edge=.004)
    porch(asset)
    interior(asset)
    roof(asset)
    asset.save('Jiuyao.blend',(15,-9,8.6),(0,.21,3.38),43.)


if __name__=='__main__':make()

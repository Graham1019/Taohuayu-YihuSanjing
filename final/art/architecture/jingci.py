"""Jingci | gate masonry, standing doors, eaves and a separate west shelter.

The 17 O09 image controls are in angles/forecourt.py. The east monument,
inscriptions, gate ornaments, lion pedestals and native forecourt stay in
place. The west shelter is an independent, adjustable interpretation.
"""
from __future__ import annotations
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

from math import sin,cos,pi,tau,atan2,hypot
from random import Random

from atelier import *
from lattice import post,corbel
from gablework import gable,courses,Plane,span

GATE=(-70.55,1484.96)
AXIS=(.992,-.126)
FLOOR=6.536
WEST=(-17.,-18.42)
WEST_PAVING=5.273
ROOF=(15.1955,11.24,5.37,4.134)
OCHRE=Finish('Ochre | 赭黄粉面',0xDFAE5D,LIME,.82,painted=True)
LEMON=Finish('Undercoat | 陈黄底灰',0xB99457,LIME,.79)
WARM=Finish('Return | 砖券内口',0x8E7C61,LIME,.8)
MOON=Finish('Moon | 砖花青灰',0x757E78,STONE,.73)
PEARL=Finish('Bead | 砖花压口',0xA09F93,STONE,.69)
MORTAR=Finish('Joint | 油灰',0x565F5C,STONE,.85)
WASH=Finish('Sill | 趴水条石',0xA7A596,STONE,.71)
RED=Finish('Lake red | 朱色边梃',0xAC4337,LACQUER,.51)
HINGE=Finish('Jamb | 磨色',0x7C3126,LACQUER,.53)
LEAF=Finish('Door | 红色门心',0x9B3631,LACQUER,.54)
CLASP=Finish('Strap | 包铜',0x8C6F4B,BRONZE,.63)
MIRROR=Finish('Copper | 鎏金面钉',0xB8894F,GILT,.56)
ENAMEL=Finish('Eave | 藏青衬底',0x405B59,LACQUER,.61)
DARKRED=Finish('Mortise | 梁下暗朱',0x71352B,LACQUER,.56)
TONGUE=Finish('Cheek | 仿木砖',0x873F2E,LACQUER,.54)
COVER=Finish('Under eave | 深褐望顶',0x563B31,WOOD,.62)
PANEL=Finish('Shelter | 素石',0x919284,STONE,.76)
GRAY=Finish('Frieze | 旧白石',0xC8C3B7,STONE,.75)
WHITE=Finish('Wash | 白垩粉墙',0xF1EBDC,LIME,.81)


def aperture(p,row,rng):
    """Four real passages through the lime wall, modelled front to rear.

    Radial rays hit all four corners of the surrounding rectangular bay.
    Both the soffit and the inner reveal share the exact ring coordinates.
    The two existing uprights behind the grille retain their old axes.
    """
    rx=9.655*.5
    zc=2.582
    bottom=.084
    top=5.073
    r=.964
    angles=sorted(set([i*tau/48 for i in range(49)]+
                  [atan2(z-zc,x)%tau for x in (-rx,rx) for z in (bottom,top)]))
    ends=[]
    for a in angles:
        ray=min(rx/max(1.e-8,abs(cos(a))),((top-zc) if sin(a)>0 else (zc-bottom))/max(1.e-8,abs(sin(a))))
        ends.append(ray)
    def ring(q,y):
        pts=[]
        for a,end in zip(angles,ends):
            d=r+(end-r)*q
            pts.append(row(d*cos(a),y,zc+d*sin(a)))
        return pts
    ys=(-.2315,.2315)
    for y in ys:
        levels=[ring(t,y) for t in (1.,.822,.463,.106,0.)]
        uv=[[(v.dot(row.u),v.z) for v in rr] for rr in levels]
        start=len(p.s.vertices)
        p.s.patch(levels,OCHRE,flip=y<0,uv=uv)
        for i in range(start,len(p.s.vertices)):
            q=p.s.vertices[i]
            dark=.158*max(0.,1.-q.z/1.053)**1.34
            lift=.017*sin(q.dot(row.u)*1.933+q.z*.077)
            value=rng.uniform(.977,1.021)+lift-dark
            p.s.tints[i]=(value,value*.991,value*.972)
    p.s.patch([ring(0.,ys[1]),ring(0.,ys[0])],WARM)
    for x in (-rx,rx):
        row.bar(p.m,x*.996,0,(top+bottom)*.5,.052,.459,top-bottom,LEMON,direction=2)
    row.bar(p.s,0,0,5.194,2*rx+.032,.535,.276,OAK)
    row.bar(p.m,0,.167,4.929,2*rx,.169,.088,LEMON)
    row.bar(p.d,0,.246,4.896,2*rx,.033,.031,GRAY)


def moonlight(p,row):
    """Turned brick surround, recessed scrolls and sockets, no opaque disc."""
    center=row.move(0,0,2.582)
    def profile(stock,steps,paint,n=48):
        rings=[[center(cos(a)*r,y,sin(a)*r) for i in range(n) for a in (i*tau/n,)] for y,r in steps]
        stock.sweep(rings,paint,caps=0)
    profile(p.m,[(-.297,1.088),(-.204,1.091),(.239,1.127),(.337,1.136),
                 (.381,1.096),(.393,1.018),(.378,.993),(.372,.943),(.326,.899),
                 (-.295,.899),(-.307,.949),(-.308,1.038),(-.297,1.088)],MOON)
    profile(p.d,[(.394,1.082),(.412,1.071),(.414,1.027),(.393,1.012)],PEARL)
    profile(p.d,[(.37,.978),(.391,.951),(.37,.926)],MORTAR)
    profile(p.d,[(-.306,.936),(-.327,.959),(-.325,1.009),(-.306,1.035)],WASH)
    for j in range(20):
        a=(j+.5)*tau/20
        e=center(cos(a)*.941,.385,sin(a)*.941)
        f=center(cos(a)*1.116,.381,sin(a)*1.116)
        p.d.beam(e,f,.044,.041,WASH,across=row.n,edge=.007)
        if j%2:
            p.f.spindle(center(cos(a)*1.048,.405,sin(a)*1.048),[(0,.032),(.025,.046),(.044,.018)],
                        PEARL,axis=row.n,count=9,caps=2)
    # Fit the unbroken jambs either side of the hole. In the original
    # frame an inserted stud runs through the former dark circle.
    for s in (-1,1):
        q=center.move(0,.24,0)
        q.bar(p.m,0,0,s*1.216,2.788,.208,.193,COVER,edge=.017)
        q.bar(p.d,0,.102,s*1.196,2.664,.061,.042,TONGUE)
        q.bar(p.f,0,.13,s*1.181,2.467,.027,.013,CLASP)
    for s in (-1,1):
        center.bar(p.m,0,-.247,s*1.216,2.821,.306,.185,OAK,edge=.019)
        center.bar(p.m,s*1.214,-.215,0,.195,.265,2.337,OAK,direction=2,edge=.011)
        center.bar(p.d,s*1.214,-.357,0,.112,.031,2.317,TONGUE,direction=2)
        center.bar(p.d,0,-.222,s*1.684,.129,.164,.884,COVER,direction=2)
    # The paired scrolls spring from the central stem. Their lips break
    # away from the darker face, so the wood and room are visible behind.
    stem=[center(x,.306,z) for x,z in ((.133,-.905),(.104,-.57),(.051,-.325),
                                       (-.022,-.05),(-.063,.274),(-.102,.533),(-.124,.915))]
    bowed(p.m,stem,.088,.083,PEARL,row.n,.008,caps=0)
    for k in (-1,1):
        for index in (-1,0,1):
            h=index*.451
            def scroll(s):
                t=s*2.48*pi
                x=.354+.336*cos(t+2.69)*(1.-.107*t)
                z=.224*sin(t+2.69)*(1.-.105*t)
                return center(k*x-index*.047,.302+.016*cos(t),h+z)
            path=[scroll(t) for t in span(23)]
            bowed(p.d,path,.069,.062,PEARL,row.n,.007)
            a=center(-index*.078,.307,h-.106)
            p.d.beam(a,path[0],.059,.062,MOON,across=row.n)
            p.f.spindle(path[-1]-row.n*.043,[(-.005,.029),(.023,.051),(.086,.044),(.114,.023)],
                        WASH,axis=row.n,count=9)
            if index:
                c=center(k*.533,.313,index*.749)
                p.m.beam(path[5],c,.06,.056,MOON,across=row.n)
            else:
                c=center(k*.918,.314,0)
                p.m.beam(path[7],c,.061,.053,MOON,across=row.n)
    for sign in (-1,1):
        q=center(.087*sign,.311,-.813*sign)
        p.d.spindle(q,[(0,.059),(.037,.081),(.058,.053)],PEARL,axis=row.n,count=10,caps=2)


def threshold(p,row):
    """True recessed red panels behind the native iron grille and nameplate."""
    row.bar(p.s,0,-.116,2.416,1.332,.213,4.833,LEAF,direction=2)
    for x in (-.593,.593):
        row.bar(p.m,x,-.023,2.401,.164,.307,4.793,RED,direction=2,edge=.016)
        row.bar(p.d,x*.829,.083,2.276,.063,.101,4.502,HINGE,direction=2,edge=.008)
    for k,(a,b) in enumerate(((.228,1.548),(1.613,2.954),(3.028,4.387))):
        h=(a+b)*.5
        row.bar(p.m,0,.05,h,1.044,.151,b-a,LEAF,direction=2,edge=.021)
        row.bar(p.d,0,.092,h,.963,.101,b-a-.106,RED,direction=2,edge=.019)
        for x in (-.474,.474):
            row.bar(p.d,x,.141,h,.039,.039,b-a-.137,HINGE,direction=2,edge=.006)
        for t in (-1,1):
            row.bar(p.d,0,.147,h+t*((b-a)*.5-.061),.981,.039,.048,HINGE,edge=.006)
        row.bar(p.m,0,-.211,h,1.026,.146,b-a-.083,HINGE,direction=2,edge=.015)
        row.bar(p.d,0,-.261,h,.921,.091,b-a-.165,LEAF,direction=2,edge=.014)
    for z in (.094,1.568,2.994,4.411,4.721):
        row.bar(p.m,0,-.019,z,1.261,.284,.163,HINGE,edge=.017)
        row.bar(p.d,0,-.237,z,1.256,.13,.161,HINGE,edge=.012)
    for j in range(6):
        for k in (-1.,1.):
            c=row(k*.383,.131,.54+j*.708)
            p.d.spindle(c,[(0,.073),(.025,.079),(.041,.064)],CLASP,axis=row.n,count=10,caps=2)
            p.f.spindle(c,[(.028,.052),(.058,.049),(.082,.036),(.092,.014)],MIRROR,axis=row.n,count=12,caps=2)
    row.bar(p.m,0,-.196,.234,1.247,.266,.189,CLASP)
    for sign in (-1,1):
        row.bar(p.f,sign*.562,-.331,.231,.077,.031,.185,MIRROR)


def raised_leaf(g,p,hall,k):
    """The two short returns clear the central visitor lane."""
    # Original inner edge 1.5165 m. Pivot the return inwards by a few
    # degrees to articulate the fold, keeping an equal width on both sides.
    edge=hall.move(1.762*k,.123)
    row=edge.angle(-k*(pi*.5+.092))
    row=row.move(.702*k)
    g.cover.wall(row(-.698),row(.698),.092,.031,3.895)
    row.bar(p.m,0,0,1.937,1.396,.129,3.814,HINGE,direction=2)
    for t in (-1,1):
        row.bar(p.m,t*.627,0,1.948,.135,.189,3.884,RED,direction=2,edge=.011)
    for i in range(3):
        z=.714+1.242*i
        for sign in (-1,1):
            row.bar(p.d,0,.065*sign,z,1.117,.054,1.09,LEAF,direction=2,edge=.008)
            row.bar(p.d,0,.079*sign,z-.561,1.226,.048,.135,RED)
    row.bar(p.d,0,0,3.84,1.362,.18,.146,RED,edge=.009)
    for h in (.269,1.864,3.532):
        p.d.spindle(edge(),[(h-.061,.063),(h+.044,.062),(h+.047,.051),(h+.082,.052)],CLASP,count=9)
        row.bar(p.f,-k*.45,0,h,.474,.223,.073,CLASP,edge=.011)


def stem(p,row,span,rng):
    n=round(span/1.426)
    step=span/n
    for k in range(n):
        axis=row.move(step*(k+.5)-span*.5)
        axis.bar(p.m,0,0,.157,step-.009,.664,.344,rng.choice(PAVERS),edge=.014)
        axis.bar(p.d,0,-.007,.369,step-.011,.582,.088,WASH,edge=.009)
        axis.bar(p.f,0,.273,.414,step-.011,.063,.03,MORTAR,edge=.004)
    row.bar(p.m,0,.021,.507,span,.457,.193,LEMON)


def cap(g):
    w,d,eave,rise=ROOF
    gable(g,'山门 · 歇山',(0.,0.,eave),(w,d),rise,1.37,.54,pitch=.298,pitch_a=.47,
          finish=COVER,accent=TONGUE,lit=False,wide=True,sweep=.491)
    # Join the existing six piercings, plaques and central ornament of
    # gateCrest to the profiled spine of the new roof, including its ends.
    p=g.part('灰脊 · 脊座与端靴')
    top=eave+rise
    for j in range(12):
        x=(j-5.5)*1.463
        h0=top+.149
        h1=top+.52
        p.m.block((x,0,(h1+h0)*.5),(1.451,.357,h1-h0),RIDGE,edge=.014)
        p.d.block((x,0,top+.487),(1.45,.398,.067),TILE_FACE,edge=.013)
    for k in (-1.,1.):
        x=(w-d*.54)*k
        p.m.block((x,0,top+.388),(.343,.357,.451),TILE_LIP,edge=.018)
        p.m.beam((x,0,top+.39),(x+.181*k,0,top+.865),.184,.193,TILE_FACE,edge=.019)
        for s in (-1.,1.):
            band=V((x,.207*s,top+.416))
            p.d.spindle(band,[(-.069,.117),(.028,.107),(.05,.079)],MOON,axis=s*Y,count=12,caps=2)
    # Boarded ceiling over the deep bay. Native ceiling beams and main
    # uprights are retained, including the old courtyard lighting points.
    ceiling=g.part('山门 · 望顶与檐口下皮')
    for j in range(-5,6):
        y=j*1.741
        ceiling.m.block((0.,y,5.342),(25.849,1.738,.142),COVER)
        for s in (-1,1):
            ceiling.d.block((0.,y+s*.638,5.267),(25.792,.067,.069),OAK,caps=0)
    for name,u in FACADES:
        transverse=abs(u.y)>.5
        width,depth=(19.155,12.854) if transverse else (25.646,9.573)
        frieze=g.part('山门 · '+name+'檐口')
        axis=Bay(V(),u).move(0,depth)
        axis.bar(frieze.s,0,.036,5.292,width+.066,.291,.249,COVER)
        axis.bar(frieze.m,0,.024,5.452,width+.15,.503,.157,TONGUE)
        axis.bar(frieze.d,0,.309,5.285,width,.066,.093,ENAMEL,edge=.008)
        axis.bar(frieze.d,0,.273,5.441,width,.113,.048,RED)
        axis.bar(frieze.d,0,.347,5.309,width,.017,.024,CLASP)
        n=3 if transverse else 5
        for j in range(n):
            x=width*((j+.5)/n-.5)
            q=axis.move(x,0,5.069)
            if not transverse and j==2:continue
            q.bar(frieze.m,0,.341,0,.36,.691,.206,DARKRED,edge=.034,direction=1)
            q.bar(frieze.d,0,.611,.024,.243,.281,.278,TONGUE,direction=2)
            q.bar(frieze.f,0,.776,.016,.139,.054,.139,ENAMEL)
            q.bar(frieze.d,0,.559,.174,.813,.211,.162,RED)
            for k in (-1,1):
                q.bar(frieze.d,k*.298,.567,.29,.144,.278,.149,ENAMEL,edge=.014)
                q.bar(frieze.f,k*.267,.672,.18,.09,.012,.067,CLASP)
        # Bridge the vertical return below the high corners.
        ss=depth+.058
        shoulder=(d-ss)/d if not transverse else (w-ss)/(d*.54)*.39
        shoulder=min(.39,max(0.,shoulder))
        clear=(w-d*.54*shoulder/.39) if not transverse else d*(1.-shoulder)
        extent=min(clear,width*.5-.127)
        stations=[2*t-1 for t in span(16)]
        a=[axis(s*extent,.06,5.43) for s in stations]
        b=[axis(s*extent,.06,eave+rise*shoulder*(.47+.53*shoulder)+
                1.37*max(0.,(abs(s*extent/clear)-.37)/.63)**2*(1-shoulder/.39)**2-.086)
           for s in stations]
        frieze.m.patch([a,b],COVER,uv=[[(q.dot(axis.u),q.z) for q in line] for line in (a,b)])


def gate():
    g=Building('np-gate','净慈寺 · 北山门',Datum(GATE,AXIS,FLOOR),'f',
               shots=('O09','jingci-rain','jingci','jingci-aerial','jingci-hall'))
    g.pivot['source']='O09、T09、D09。原有寺门轴线与地台高程保持。'
    g.pivot['scope']='山门正背墙、窗圈、两侧实扇、闩板和屋面。原柱网、门栅、梁、匾、屋脊花窗、石狮与石阶由程序组装。'
    rng=Random(2703)
    for k in (-1,1):
        row=Bay(V(),k*X).move(0,9.614)
        name='正门' if k<0 else '寺内'
        lintel=g.part(name+' · 门枋与门槛')
        lintel.m.block(row(0,-.034,4.947),(6.807,.521,.261),RED,edge=.011)
        lintel.d.block(row(0,.259,4.844),(6.321,.114,.057),CLASP)
        for s in (-1,1):
            tag=name+(' 左' if s<0 else ' 右')
            a=row.move(s*8.119,-.148)
            wall=g.part(tag+' · 黄墙与石脚')
            aperture(wall,a,rng)
            moonlight(g.part(tag+' · 圆窗券与涡纹'),a)
            stem(wall,a,9.693,rng)
            g.cover.wall(a(-4.822),a(4.822),.231,0.,5.381)
            leaf=row.move(s*2.592)
            p=g.part(tag+' · 朱扇与包铜')
            threshold(p,leaf)
            if k<0:raised_leaf(g,p,row,s)
            else:
                for q in (-1,1):
                    leaf.bar(p.m,q*.562,.156,2.351,.116,.102,4.529,HINGE,direction=2)
                for z in (.163,1.588,2.96,4.401):
                    leaf.bar(p.d,0,.156,z,1.152,.105,.127,RED)
            g.cover.wall(leaf(-.692,-.116),leaf(.692,-.116),.172,0.,4.73)
        flank=Bay(V(),-k*Y).move(0,12.904)
        p=g.part(('西' if k>0 else '东')+' · 耳墙')
        flank.bar(p.s,0,0,2.478,19.276,.426,5.196,OCHRE)
        stem(p,flank,19.283,rng)
        g.cover.wall(flank(-9.59),flank(9.59),.193,0.,5.218)
    cap(g)
    g.mark('35 · 原匾额',V((0,10.13,3.958)))
    g.mark('18 · 寺内匾额',V((0,-10.001,4.531)))
    g.save('JingciGate.blend',(-9.521,26.443,3.154),(.217,9.617,2.718),35.)


def board(b):
    """Unlettered stone within a lime return. Inscription evidence is missing."""
    p=b.part('碑亭 · 素石与背屏')
    north=Bay(V(),-X).move(0,-.516)
    north.bar(p.s,0,0,2.192,3.936,.471,4.374,WHITE)
    north.bar(p.m,0,0,.252,3.966,.582,.517,MOON,edge=.011)
    north.bar(p.d,0,0,.547,4.038,.602,.131,WASH,edge=.016)
    north.bar(p.d,0,-.191,4.072,3.934,.144,.207,GRAY)
    b.cover.wall(north(-1.93),north(1.93),.289,0.,4.326)
    north.bar(p.s,0,.414,.173,1.435,.778,.349,MOON,edge=.022)
    north.bar(p.m,0,.431,.386,1.509,.794,.117,WASH,edge=.016)
    outline=[(-.539,.4),(.539,.4),(.539,2.752),(.472,2.894),
             (.293,2.956),(.134,3.061),(0,3.087),(-.131,3.061),
             (-.29,2.956),(-.478,2.894),(-.539,2.752)]
    p.m.carved([north(x,.381,z) for x,z in outline],north.n,.273,MOON)
    north.bar(p.d,0,.53,1.501,.843,.029,1.826,PANEL,edge=.008,direction=2)
    for side in (-1,1):
        north.bar(p.d,side*.451,.538,1.494,.039,.041,1.912,WASH,edge=.007,direction=2)
        north.bar(p.d,0,.547,1.49+side*.949,.954,.04,.048,WASH,edge=.006)
        # Restrained chamfer and a broad rounded cap. Keep this stone
        # undecorated until a legible record of the west face is available.
        north.bar(p.d,side*.54,.403,1.631,.061,.219,2.274,WASH,direction=2,edge=.009)
    crown=[north(x,.469,z+.035) for x,z in outline[2:-1]]
    bowed(p.d,crown,.158,.067,WASH,north.n,.009)
    north.bar(p.d,0,.489,2.457,.965,.147,.069,WASH,edge=.008)
    north.bar(p.d,0,.629,.428,1.287,.36,.081,GRAY,edge=.009)
    north.bar(p.m,0,-.261,4.145,4.142,.164,.211,COVER,edge=.015)
    for s in (-1,1):
        north.bar(p.m,s*1.933,-.205,2.276,.151,.253,4.339,HINGE,direction=2)
        north.bar(p.d,s*1.858,.247,2.297,.061,.069,3.449,OAK,direction=2,edge=.007)
    for j in range(-2,3):
        north.bar(p.d,j*.733,-.289,.275,.726,.064,.398,MOON,edge=.009)
    b.cover.wall(north(-.702,.576),north(.702,.576),.247,0.,.45)
    b.cover.wall(north(-.533,.406),north(.533,.406),.132,0.,3.081)
    b.mark('留白 · 文字未识',north(0,.54,1.572))
    # The short screen returns on both sides, well behind the open posts.
    for side in (-1,1):
        row=Bay(V(),Y*side).move(.805*side,1.968)
        row.bar(p.s,0,0,2.17,2.394,.219,4.241,WHITE)
        row.bar(p.m,0,0,.262,2.43,.294,.528,MOON)
        row.bar(p.d,0,.005,.565,2.414,.349,.086,WASH,edge=.012)
        row.bar(p.m,0,0,4.161,2.412,.271,.275,TONGUE,edge=.011)
        row.bar(p.d,-side*1.138,0,2.141,.137,.271,4.184,TONGUE,direction=2)
        b.cover.wall(row(-1.18),row(1.18),.151,0.,4.241)


def body(b):
    p=b.part('碑亭 · 木柱与素枋')
    r=b.part('碑亭 · 檐口压线')
    for face,u in FACADES:
        row=Bay(V(),u).move(0,2.016)
        col=row.move(2.016)
        post(p,col,4.197,.132,finish=TONGUE)
        b.cover.wall(col(),col(),.164,0.,4.317)
        corbel(p,col.angle(pi/4),4.124,1.019)
        for x in (-1.334,-.682,.0,.682,1.334):
            corbel(r,row.move(x),4.196,.7,outer=False)
        row.bar(p.s,0,0,4.119,4.281,.28,.243,HINGE,edge=.013)
        row.bar(p.d,0,.086,3.968,4.067,.121,.093,TONGUE,edge=.009)
        row.bar(r.d,0,.147,4.084,4.038,.086,.059,ENAMEL,edge=.006)
        row.bar(p.m,0,.352,4.283,4.791,.266,.249,COVER)
        row.bar(r.f,0,.479,4.258,4.783,.037,.031,MIRROR)
        for direction in (-1.,1.):
            p.m.beam(row(direction*2.008,0,3.606),row(direction*1.424,0,4.109),.127,.119,HINGE,
                     across=row.n,edge=.013)
            row.bar(r.d,direction*1.902,.013,3.698,.227,.126,.091,RED,edge=.009)
        for j in range(3):
            q=row.move((j-1)*1.327,0.)
            q.bar(r.m,0,.191,4.169,.195,.527,.131,TONGUE,direction=1)
    p.m.block((0,0,4.337),(4.636,4.663,.161),COVER)
    for i in range(-5,6):
        p.d.block((i*.404,0.,4.232),(.089,4.341,.105),OAK)
    for y in (-1.217,1.218):
        p.d.block((0.,y,4.166),(4.12,.097,.108),TONGUE,edge=.009)


def roof(b):
    top=4.312
    span_m=3.017
    apex=5.818
    for j,(name,u) in enumerate(FACADES):
        row=Bay(V((0.,0.,top)),u)
        plane=Plane(row,span_m,span_m,.136,.136,apex-top,.46,pitch_a=.438,heel=2.36)
        p=b.part('碑亭 · '+name+'坡')
        plane.body(p,n=16)
        courses(b,plane,'碑亭 · '+name,Random(123+j),.219,finish=COVER,highlight=TONGUE)
        path=[plane.edge(k) for k in span(15)]
        delta=-(path[1]-path[0]);delta.z=0
        delta.normalize()
        side=Z.cross(delta)
        lip=path[0]+delta*.103
        h=[lip+Z*.301]+[q+Z*(.069+.218*(1-i/15)**9) for i,q in enumerate(path)]
        bowed(p.s,h,.141,.153,RIDGE,side,.018)
        bowed(p.d,[v+Z*.083 for v in h],.159,.052,TILE_FACE,side,.013)
        bowed(p.m,[v-Z*.116 for v in path],.147,.136,COVER,side,.011)
        outline=[path[2]-Z*.214,path[1]-Z*.218,path[0]-Z*.196,lip-Z*.073,
                 lip+delta*.077+Z*.049,lip+Z*.027,path[1]-Z*.022,path[2]-Z*.103]
        p.m.carved(outline,side,.126,TONGUE)
    p=b.part('碑亭 · 灰陶攒尖')
    p.s.spindle((0,0,apex),[(-.174,.231),(.038,.322),(.135,.278),(.176,.209),
                            (.258,.197),(.317,.163),(.532,.081)],TILE_FACE,count=16)
    p.d.spindle((0,0,apex),[(.157,.227),(.187,.244),(.237,.213)],TILE_LIP,count=16,caps=0)
    p.m.spindle((0,0,apex),[(.473,.067),(.535,.134),(.644,.081),(.713,.036)],MOON,count=14)
    b.cover.roof(V(),2*span_m,2*span_m,top+.38*(apex-top))


def shelter():
    v=V((AXIS[0],AXIS[1],0.)).normalized()
    u=V((-v.y,v.x,0.))
    q=V((*GATE,0.))+v*WEST[0]+u*WEST[1]
    b=Building('np-west','净慈寺 · 西侧小亭',Datum((q.x,q.y),AXIS,WEST_PAVING),'west',
               shots=('O09','jingci','jingci-aerial'))
    b.pivot['local_to_gate_m']=WEST
    b.pivot['uncertainty_m']=[3.,5.]
    b.pivot['evidence']='O09 右缘白壁、深色四柱、素石露出。纵深与背面推断，题字不复原。'
    deck=b.part('碑亭 · 台基与压顶')
    deck.s.block((0.,0.,-.245),(5.927,5.923,.367),MOON)
    deck.m.block((0.,0.,-.186),(6.063,6.058,.104),WASH,edge=.012)
    rng=Random(345)
    for i in range(-3,4):
        for j in range(-3,4):
            deck.d.block((i*.864,j*.864,-.046),(.855,.853,.106),rng.choice(PAVERS),edge=.005,
                         tex=(rng.uniform(-2.,2.),rng.uniform(0.,1.)))
    deck.m.block((0.,0.,-.088),(6.06,6.06,.122),PAVERS[1],edge=.007)
    for name,axis in FACADES:
        line=Bay(V(),axis).move(0,2.991)
        line.bar(deck.m,0,0,-.064,6.06,.097,.129,WASH,edge=.01)
        for k in range(-2,3):
            line.bar(deck.d,k*1.194,.038,-.2,1.182,.046,.093,MOON)
    b.cover.floor(V(),6.06,6.06,0.)
    board(b)
    body(b)
    roof(b)
    b.mark('北阶外口 · 原地面',V((0.,4.176,-.273)))
    b.mark('北阶相接',V((0.,3.01,0.)))
    b.save('JingciShelter.blend',(-4.867,9.961,1.277),(.073,0,2.597),37.)


if __name__=='__main__':
    gate()
    shelter()

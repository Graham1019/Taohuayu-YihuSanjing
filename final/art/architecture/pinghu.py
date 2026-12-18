"""Pinghu Autumn Moon. Hall, lakeside paving, open stone rail and west fretwork."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

from random import Random
from math import sqrt, radians
from atelier import *
from gablework import gable

DATUM=Datum((-342.56,-1039.71),(1/sqrt(2),-1/sqrt(2)),1.15)
CENTER=V((0.,-11.075,0.))
BEDS=[(-8.3,8.5),(-8.3,11.84),(8.3,14.7)]
CAP=Finish('Cap | 望柱顶',0xC7C3B4,STONE,.72)
LOWER=Finish('Foot | 坐凳底',0xACA99B,STONE,.74)
JOINT=Finish('Mortar | 砌缝',0x6B6C67,STONE,.85)
WASH=Finish('Recess | 栏脚外折沿',0xB3AE99,STONE,.73,212)
SHAFT=Finish('Post | 望柱身',0xBBB6A6,STONE,.76)
STRIPS=tuple(Finish(f'Glass tube {i+1} | 灯罩',v,LANTERN,.57,211)
             for i,v in enumerate((0xF9CD8C,0xA8895D,0xD9AE76,0xF4C87E)))
TUBES=tuple(Finish(f'Hidden source {i+1} | 托灯',v,LANTERN,.61)
            for i,v in enumerate((0xFBD899,0xF2CE87,0xC4A779)))
WALL=Finish('Gable | 山花',0xE4DECC,LIME,.74,211)
FRAME=Finish('Walnut | 窗枋',0x59382A,WOOD,.56)
CORE=Finish('Chestnut | 裙板',0x7F5340,LACQUER,.46)
VERGE=Finish('Dark edge | 乌木线',0x462B22,WOOD,.51)
BAR=Finish('Rear | 里档',0x895F42,LACQUER,.51)
STEEL=Finish('Pin | 金属插销',0xA7804D,BRONZE,.38)
PLATE=Finish('Upper screen | 隔扇灯纸',0xC7A57A,WINDOW,.52,214)
HANGER=Finish('Lower end | 灯下纱帘',0xAA9A80,WINDOW,.51,213)
PAPER=tuple(Finish(f'Translucent paper {i+1} | 里纱',v,WINDOW,.6,t)
            for i,(v,t) in enumerate(((0xB39672,.05),(0x978776,.17),(0x988871,.3),(0xB9A98B,.63))))
RIM=Finish('Dark finish | 漆边',0x49352C,LACQUER,.54)
LAC=Finish('Wear | 打磨',0x825D45,LACQUER,.47)
LINEN=Finish('Paper roll | 画芯',0xD8CEB0,LIME,.73)
SHEAF=Finish('Cloth | 缎封',0x446061,LACQUER,.66)


def stone_course(stock,face,left,right,low,high,rng,idx):
    """Carve the water-contact bed in three courses; wet zone follows each stone."""
    if idx!=0:
        face.bar(stock,(left+right)*.5,-.092,low+.5*(high-low),
                 right-left,.169,high-low,rng.choice(PAVERS),edge=.009,tex=(rng.random()*4,rng.random()))
        return
    a,b=left,right
    points=[]
    colours=[]
    tint=rng.uniform(.93,1.)
    for i in range(10):
        t=i/9
        x=a+(b-a)*t
        shift=rng.uniform(-.006,.004)
        damp=-1.15+.126+.041*sin(3.1*x)+.027*sin(6.61*x)+rng.uniform(-.027,.041)
        points.append([(x,-.19,low),(x,-.031,low),(x,-.014+shift,low+.05),
                       (x,-.009+shift,damp-.053),(x,shift-.008,damp),(x,shift-.012,damp+.036),
                       (x,shift-.009,high-.014),(x,-.024,high),(x,-.19,high)])
        base=rng.uniform(.83,.94)*tint
        colours.append([(base*k,base*g,base*v) for k,g,v in
                        ((.73,.77,.68),(.65,.67,.61),(.67,.68,.56),(.68,.74,.55),
                         (.81,.83,.61),(.935,.94,.827),(.98,.976,.93),(.97,.97,.934),(.835,.84,.79))])
    origin=len(stock.vertices)
    # Local x, outer, height is left-handed. Reverse the section.
    stock.sweep([[face(*p) for p in reversed(record)] for record in points],DAMP,soft=True)
    for i,row in enumerate(colours):
        for j,col in enumerate(reversed(row)):
            stock.tints[origin+i*len(row)+j]=col


def podium(b):
    rng=Random(72911)
    p=b.part('板台 · 原步面与砌体')
    p.s.block(CENTER-Z*.794,(23.072,10.928,1.431),JOINT)
    p.s.block(CENTER-Z*.115,(23.266,11.11,.226),JOINT)
    b.cover.floor(CENTER,23.3,11.15,0)
    for label,u in FACADES:
        end=abs(u.y)>.5
        face=Bay(CENTER,u).move(0,11.647 if end else 5.575)
        width=10.732 if end else 23.3
        n=8 if end else 17
        p=b.part('砌石 · '+label+'护岸')
        # Separate jambs at the four corners. Offset the vertical joints
        # of the next course by half the dressed length.
        for j,(lo,hi) in enumerate(((-1.344,-.828),(-.817,-.513),(-.501,-.198))):
            joints=[-.5*width]+[(i+.5*(j%2)-n/2)*width/n for i in range(1-j%2,n)]+[.5*width]
            for x,x2 in zip(joints,joints[1:]):
                stone_course(p.d,face,x+.006,x2-.006,lo,hi,rng,j)
        length=10.563 if end else 23.31
        for i in range(n):
            x=((i+.5)/n-.5)*length
            face.bar(p.m,x,-.116,-.098,length/n-.008,.278,.211,rng.choice((SHAFT,LOWER,PIER)),
                     edge=.014,tex=(rng.random()*2,0.))
            face.bar(p.d,x,-.037,-.2,length/n-.014,.083,.029,LOWER,edge=.004)
            face.bar(p.f,x,.003,-.194,length/n-.036,.013,.018,JOINT)
    # Three beds cut out of the paving, leaving the original lights, rims
    # and rooted trees in native geometry.
    p=b.part('石台 · 错缝铺地与三棵树穴')
    for j in range(15):
        lo=5.76+j*.708
        hi=lo+.708
        a=-11.381
        while a<11.38:
            span=rng.uniform(1.19,1.643)
            if j%2 and a<-11:span*=.58
            e=11.381 if (11.381-a)<span+.428 else a+span
            rects=[(a,e,lo,hi)]
            for x,z in BEDS:
                if e<x-.66 or a>x+.66 or lo>z+.66 or hi<z-.66:continue
                rects=[(a,min(e,x-.66),lo,hi),(max(a,x+.66),e,lo,hi),
                       (max(a,x-.66),min(e,x+.66),lo,min(hi,z-.66)),
                       (max(a,x-.66),min(e,x+.66),max(lo,z+.66),hi)]
            for x0,x1,z0,z1 in rects:
                if min(x1-x0,z1-z0)<.035:continue
                p.d.block(((x0+x1)*.5,-(z0+z1)*.5,-.018+rng.uniform(-.001,.001)),
                          (x1-x0-.011,z1-z0-.011,.052),rng.choice(PAVERS),edge=.004,
                          tex=(rng.random()*4,rng.random()*3))
            a=e
    for i,(x,z) in enumerate(BEDS):
        b.mark('原种植槽 '+str(i+1),(x,-z,0))
    b.mark('原桌轴 · 茶壶与书籍仍由程序处理',(0,-7.778*sqrt(2),0))


def parapet(b,name,face,width,side,vertical):
    """Keep all twelve native iron lights and their exact post coordinates."""
    p=b.part('透栏 · '+name+'石栏')
    lights=b.part('灯槽 · '+name+'挡片与分段光源')
    n=6 if vertical else 12
    rng=Random(833+side+(9 if vertical else 0))
    ends=[(j-n*.5)*width/n for j in range(n+1)]
    if not vertical:
        ends[0]=-11.5
        ends[-1]=11.5
    else:
        # The corner post is shared. Only its outer faces should meet.
        ends[-1 if side>0 else 0]=side*5.44
    height=.853 if vertical else .854
    b.cover.wall(face(ends[0]),face(ends[-1]),.10,0.,height)
    for j,x in enumerate(ends):
        if not vertical or abs(x-5.44*side)>.02:
            face.bar(p.m,x,0,.422,.237,.24,.78,SHAFT,edge=.014,direction=2)
            face.bar(p.d,x,0,.131,.271,.251,.227,LOWER,edge=.011)
            face.bar(p.d,x,0,.785,.256,.252,.061,CAP,edge=.008)
            face.bar(p.d,x,0,height-.019,.278,.26,.038,CAP,edge=.011)
            face.bar(p.f,x,0,.751,.25,.251,.019,SHAFT,edge=.003)
            if j%2:
                b.mark(name+' · 原铁灯 '+str(j),face(x,0,height))
                p.f.spindle(face(x,0,height),[(0,.108),(.009,.111),(.021,.101)],IRON,count=12)
                for off in (-1,1):
                    p.f.spindle(face(x+off*.081,.073,height),[(0,.008),(.013,.008)],STEEL,count=6)
        if j==n:break
        length=ends[j+1]-x
        mid=x+length/2
        face.bar(p.s,mid,0,.147,length-.195,.22,.202,LOWER,edge=.013)
        face.bar(p.m,mid,0,.241,length-.219,.235,.044,CAP,edge=.009)
        face.bar(p.s,mid,0,.68,length-.196,.188,.132,CAP,edge=.013)
        face.bar(p.d,mid,0,.619,length-.232,.163,.032,SHAFT,edge=.004)
        # Carved shoulder transitions continuously into the underside
        # of the rail. The two slots remain true apertures from both sides.
        shape=[(-.254,.615),(-.23,.577),(-.177,.569),(-.165,.543),(-.131,.527),
               (-.112,.498),(-.091,.411),(-.083,.26)]
        p.m.carved([face(mid+i,0,z) for i,z in shape]+[face(mid-i,0,z) for i,z in reversed(shape)],
                   face.n,.141,SHAFT)
        face.bar(p.d,mid,0,.287,.204,.173,.067,SHAFT,edge=.011)
        face.bar(p.f,mid,0,.585,.498,.156,.031,SHAFT,edge=.005)
        for turn in (-1,1):
            xk=mid+turn*(.5*length-.119)
            lip=[(0,.609),(-.153,.609),(-.151,.585),(-.115,.579),(-.081,.546),
                 (-.069,.518),(-.031,.517),(-.025,.437),(0,.42)]
            p.d.carved([face(xk+a*turn,0,h) for a,h in lip],face.n,.134,SHAFT)
        # The k4:212 wash is confined to the outer return. Warm, low
        # strips are grouped into unequal cut lengths, with an inner hood.
        face.bar(p.m,mid,.114,.153,length-.267,.023,.141,WASH,edge=.006)
        face.bar(lights.m,mid,.146,.045,length-.04,.078,.023,IRON,edge=.003)
        face.bar(lights.m,mid,.184,.048,length-.055,.007,.018,BRASS)
        face.bar(lights.m,mid,.124,.021,length-.04,.03,.044,IRON)
        for i in range(4):
            pitch=length*.25
            xk=x+pitch*(i+.5)
            lamp=rng.choice(STRIPS)
            face.bar(lights.m,xk,.151,.02,pitch-rng.uniform(.011,.024),.041,.04,lamp,edge=.007)
            for sep in (-1.,1.):
                face.bar(lights.d,xk+sep*(pitch*.5-.011),.157,.022,.014,.041,.045,BRASS)
            face.bar(lights.f,xk,.176,.024,.123,.007,.016,rng.choice(TUBES))
        for off in (-1.,1.):
            a=mid+.577*off
            face.bar(lights.d,a,.15,.065,.108,.046,.031,IRON,edge=.005)
            lights.f.pipe(face(a,.15,.061),face(a,.15,.093),.01,STEEL,count=6)


def terrace():
    b=Building('ph-quay','平湖秋月 · 临湖三面栏与铺装',DATUM,'f',shots=('O03','tea','pinghu-rain'))
    podium(b)
    # Direct the rows so their local outward vector always faces the lake.
    parapet(b,'南',Bay(V((0.,-16.52,0.)),X),23.09,0,False)
    for sign in (-1,1):
        parapet(b,'东' if sign>0 else '西',Bay(V((11.5*sign,-11.08,0)),Y*sign),11.04,-sign,True)
    b.save('MoonQuay.blend',(16.,-26.,6.2),(.7,-13.2,.64),42.)




def interlock(row,p,knots,z,bar,depth=.049,base=-.005,finish=RIM):
    """Centreline runs are cut back to meet the adjoining shoulder. Small
    rebates on the outward and inward skins retain the legible glue line."""
    for j,((x,h),(u,k)) in enumerate(zip(knots,knots[1:])):
        vertical=abs(x-u)<.0001
        length=abs(k-h)+abs(x-u)
        dx,dy=.5*(x+u),z+.5*(h+k)
        shrink=.5*bar*(1 if vertical else -1)
        start=shrink if j else 0.
        end=shrink if j+2<len(knots) else 0.
        length-=start+end
        if vertical:dy+=.5*(start-end)*(1. if k>=h else -1.)
        else:dx+=.5*(start-end)*(1. if u>=x else -1.)
        row.bar(p.d,dx,base,dy,bar if vertical else length,depth if vertical else depth+.004,
                length if vertical else bar,finish,direction=2 if vertical else 0,edge=.0027,
                caps=0 if vertical else ((0 if x<u else 1) + (0 if x>u else 2) if j==0 else 3))
        if j%3==1:
            # Scattered worn arris on the upward-facing lip, never an all-round outline.
            row.bar(p.f,dx+.5*bar-.003 if vertical else dx,base-depth*.5-.001,
                    dy if vertical else dy+.5*bar-.004,.003 if vertical else length*.587,
                    .004,length*.511 if vertical else .003,LAC,direction=2 if vertical else 0)


def fretwork(b):
    """Measured from _K1A1473. The camera station and the west-post spacing
    are inherited. The 873-pixel picture opening controls ratios only."""
    face=Bay(V((-7.19,7,0)),Y)
    p=b.part('月波 · 西亭窗外框与下挂')
    b.cover.wall(face(-1.859),face(1.859),.074,0.,.961)
    for x in (-1.745,1.745):
        face.bar(p.m,x,0,1.402,.079,.114,2.458,FRAME,edge=.007,direction=2)
        for k in (-1,1):
            face.bar(p.d,x,k*.058,1.403,.033,.017,2.429,VERGE,edge=.003,direction=2)
    for z,w,d,h,paint in ((.397,3.72,.17,.095,FRAME),(.451,3.477,.132,.03,OAK),
                           (.741,3.466,.086,.035,RIM),(.844,3.478,.096,.035,RIM),
                           (.893,3.723,.149,.083,FRAME),(.932,3.695,.137,.021,OAK),
                           (2.274,3.452,.07,.036,RIM),(2.565,3.721,.108,.068,FRAME),
                           (2.693,3.741,.14,.193,FRAME)):
        face.bar(p.m,0,0,z,w,d,h,paint,edge=min(.01,h*.18))
    face.bar(p.m,0,0,.157,3.723,.454,.11,FRAME,edge=.012)
    for i in range(1,8):
        x=(i/8-.5)*3.478
        face.bar(p.d,x,0,.284,.061,.1,.161,OAK,direction=2,edge=.005)
        face.bar(p.d,x,.005,.79,.027,.074,.083,VERGE,direction=2,edge=.002)
        face.bar(p.d,x+.068,.005,.79,.027,.074,.083,VERGE,direction=2,edge=.002)
    # Repeated square wave, 17 rises across the lower rail. Alternate
    # ties land on the crest from above and at the trough from below.
    p=b.part('月波 · 1473 断面与穿榫')
    n=17
    dx=3.43/n
    path=[(-1.715,0)]
    for i in range(n):
        x=(i-n*.5)*dx
        path.extend([(x+dx*.25,0),(x+dx*.25,.126),(x+dx*.75,.126),(x+dx*.75,0)])
        face.bar(p.d,x+dx*.5,-.006,.695,.033,.058,.075,RIM,direction=2,edge=.003)
        if i:
            face.bar(p.d,x,-.006,.488,.031,.056,.072,RIM,direction=2,edge=.003)
            if i%3==1:
                p.f.pipe(face(x,-.047,.517),face(x,-.033,.517),.0064,EDGE,count=8)
    path.append((1.715,0))
    interlock(face,p,path,.523,.033,.061,-.005)
    # Lintel knot. The hooks return around the rail with the upper
    # run carried by the rear leaf, a clear tenon shoulder at each corner.
    p=b.part('月波 · 1473 上挂回纹')
    dx=3.43/4
    for i in range(4):
        bay=face.move((i-1.5)*dx)
        for j in (-1.,1.):
            points=[(t*j*dx,s) for t,s in ((.5,.227),(.367,.227),(.367,.132),(.245,.132),
                    (.245,.224),(.109,.224),(.109,.07),(.252,.07),(.252,0))]
            interlock(bay,p,points,2.281,.023,.048,-.015)
            points=[(t*j*dx,s) for t,s in ((.5,0),(.434,0),(.434,.091),(.317,.091),
                    (.317,.267),(.208,.267),(.208,.151),(.042,.151),(.042,.267))]
            interlock(bay,p,points,2.281,.023,.046,.011,FRAME)
        bay.bar(p.d,0,-.003,2.29,.16,.059,.031,FRAME,edge=.003)
        for x in (-.329,.329):
            bay.bar(p.d,x,.012,2.515,.029,.042,.091,RIM,direction=2)
    for k in (-1.,1.):
        interlock(face,p,[(k*a,v) for a,v in ((1.745,0),(1.629,0),(1.629,.108),
                  (1.51,.108),(1.51,.16))],2.111,.026,.051)
        for z in (.782,.962,2.224,2.594):
            face.bar(p.d,k*1.75,-.064,z,.041,.015,.127,SILL,edge=.004)
            for v in (-.046,.046):
                p.f.pipe(face(k*1.75,-.076,z+v),face(k*1.75,-.068,z+v),.005,STEEL,count=8)


def casement(p,face,width,base,top,*,cloth=None,upright=True,hinge=1,lever=False):
    h=top-base
    stance=face.move(0,0,base)
    thick=.041 if h<2.12 else .053
    border=width-.009
    field=border-thick*2
    toe=.476 if upright and h>2.12 else .068
    head=h-.071
    for s in (-1,1):
        x=s*.5*(border-thick)
        stance.bar(p.m,x,0,h*.5,thick,.103,h,FRAME,edge=.004,direction=2)
        stance.bar(p.d,x,.053,h*.5,.016,.015,h-.056,CORE,edge=.002,direction=2)
    for z in (toe,head):
        stance.bar(p.m,0,0,z,field,.086,.071,FRAME,edge=.004)
        stance.bar(p.d,0,.041,z,field+.011,.023,.023,BAR,edge=.003)
    if toe>.39:
        stance.bar(p.m,0,0,.21,field,.062,.465,VERGE,direction=2)
        for side in (-1,1):
            stance.bar(p.d,0,side*.026,.24,field-.051,.032,.328,CORE,direction=2,edge=.009)
            for z in (.09,.39):
                stance.bar(p.f,0,side*.041,z,field-.056,.011,.014,EDGE)
    if cloth:
        # Screen is recessed behind the sticks. Each sash has its own
        # panel, only where closed. All other knuckles are open in depth.
        stance.bar(p.m,0,-.021,(toe+head)*.5,field,.011,head-toe,cloth,direction=2)
    pitch=(head-toe-.067)
    mid=(head+toe)*.5
    for f in (-.25,0,.25):
        stance.bar(p.d,field*f,.009,mid,.019,.047,pitch,VERGE,direction=2,edge=.0021,caps=0)
    for t in ((.212,.433,.742,.911) if h>2.12 else (.33,.665)):
        z=toe+.033+pitch*t
        stance.bar(p.d,0,.009,z,field,.054,.024,RIM,edge=.003,caps=0)
    if lever:
        for z in (.27*h,h*.766):
            x=hinge*.5*border
            stance.bar(p.d,x-hinge*.046,.057,z,.081,.015,.032,STEEL,edge=.004)
            p.d.spindle(stance(x,.063,z),[(-.064,.011),(-.056,.019),(.048,.019),(.057,.013)],BRASS,count=8)
            p.f.pipe(stance(x-.061*hinge,.075,z),stance(x-.061*hinge,.061,z),.0065,SILL,count=8)
        x=-hinge*.5*(border-thick)
        z=.5 if h<2.6 else 1.046
        stance.bar(p.d,x,.063,z,.041,.013,.171,STEEL,direction=2,edge=.005)
        p.d.pipe(stance(x,.087,z-.052),stance(x,.087,z+.052),.0095,BRASS,count=8)
        for sign in (-1.,1.):
            p.d.pipe(stance(x,.086,z+.052*sign),stance(x,.063,z+.052*sign),.009,BRASS,count=8,caps=0)


def glazing(b,top=False):
    label='楼上' if top else '御书楼'
    w,d,h,level=(13.015,8.063,2.411,5.272) if top else (12.51,7.19,3.898,0.)
    center=V((0.,-.5,level))
    low=.234 if top else .048
    high=h-(.482 if top else .63)
    for j,(name,u) in enumerate(FACADES):
        p=b.part(label+' · '+name+'窗')
        end=j%2==1
        face=Bay(center,u).move(0,(w if end else d)*.5)
        span=d if end else w
        count=2 if end else 3
        dx=span/count
        # One continuous stile at every join. Last upright belongs to
        # the perpendicular return, including where the doors fold open.
        for k in range(count):
            x=dx*(k-count*.5)
            face.bar(p.m,x,0,.5*h,.139,.141,h,FRAME,edge=.011,direction=2)
            x+=.5*dx
            bay=face.move(x)
            gap=dx-.143
            portal=not top and not end and k==1
            bay.bar(p.m,0,0,high+.045,gap,.169,.095,FRAME,edge=.009)
            bay.bar(p.m,0,0,h-.102,gap,.153,.232,FRAME,edge=.009)
            # Open transom: two short rails let daylight reach the ceiling.
            height=h-high-.272
            for xk in range(1,18):
                bay.bar(p.d,(xk/18-.5)*gap,0,high+.093+.5*height,.033,.069,height,FRAME,direction=2)
            for sign in (-1.,1.):
                bay.bar(p.d,0,sign*.026,high+.197,gap,.021,.034,CORE)
            if portal:
                for sign in (-1.,1.):
                    leaf=bay.move(sign*(gap*.5-.028),-.016).angle(sign*.877)
                    width=.984
                    casement(p,leaf.move(-sign*width*.5),width,low,high-.011,lever=True,hinge=sign)
                    b.cover.wall(leaf(),leaf(-sign*width),.066,level,level+high)
                continue
            bottom=low if not end else (.242 if top else .773)
            bay.bar(p.s,0,0,.5*bottom,gap,.163,bottom,VERGE if not end else WARMWHITE)
            bay.bar(p.m,0,0,bottom,gap,.234,.081,FRAME,edge=.012)
            b.cover.wall(bay(-dx*.5),bay(dx*.5),.084,level,level+h)
            n=6 if top or not end else 5
            width=gap/n
            for i in range(n):
                leaf=bay.move((i+.5-n*.5)*width)
                hinged=(not top and ((end and i==2) or (not end and i==(3 if k==0 else 1))))
                cloth=None
                if top:cloth=PLATE if end else PAPER[(i//2+j+k)%3]
                elif end:
                    if i in (0,4):cloth=HANGER
                    elif j==3 and i==1:cloth=PAPER[2]
                elif i in (0,5):cloth=PAPER[(k+j)%4]
                sign=1 if (i+k)%2 else -1
                if hinged:
                    angle={(1,0):.554,(1,1):.745,(3,0):.783,(3,1):.451}.get((j,k),.434)
                    leaf=leaf.move(sign*.5*width).angle(-sign*angle).move(-sign*.5*width)
                casement(p,leaf,width,bottom+.039,high-.005,cloth=cloth,upright=not end,
                         lever=hinged or (not top and i==4),hinge=sign)
        if not top:
            for k in (-1.,1.):
                downwash(p,face,k*.304*span,-.782,h-.222,.458,.047)

def stand(b,face,size,key):
    """Small timber stand with pierced aprons and a rear shelf below the end sash."""
    p=b.part('室内 · '+key)
    face.bar(p.m,0,0,.787,size,.525,.076,OAK,edge=.009)
    face.bar(p.d,0,0,.736,size-.046,.491,.042,VERGE,edge=.007)
    face.bar(p.d,0,.01,.622,size-.198,.049,.141,CORE)
    face.bar(p.m,0,0,.236,size-.098,.423,.042,FRAME,edge=.005)
    for s in (-1.,1.):
        face.bar(p.d,0,.202*s,.654,size-.191,.051,.113,FRAME,edge=.009)
        face.bar(p.f,0,.225*s,.686,size-.206,.017,.019,BAR,edge=.003)
        for h in (-1.,1.):
            foot=face(h*(.5*size-.126),s*.185,.01)
            p.d.spindle(foot,[(0,.037),(.016,.045),(.064,.041),(.122,.032),(.716,.041)],OAK,count=9)
            x=face.move(h*(.5*size-.139),s*.185)
            outline=[(0,.458),(.056,.458),(.06,.508),(.107,.565),(.206,.575),
                     (.236,.592),(.246,.617),(0,.622)]
            p.f.carved([x(-h*i,0,j) for i,j in outline],face.n,.034,CORE)
    b.cover.wall(face(-.5*size+.133),face(.5*size-.133),.243,0.,.829)


def lamp(p,face,low):
    c=face(0,0,low)
    p.m.spindle(c,[(0,.129),(.025,.13),(.039,.114),(.066,.086),(.124,.082),(.135,.116)],FRAME,count=10)
    p.m.spindle(c,[(.133,.102),(.149,.112),(.444,.098),(.459,.092)],SHADELIGHT,count=12)
    p.d.spindle(c,[(.445,.096),(.462,.109),(.483,.084),(.491,.057),(.52,.049)],FRAME,count=10)
    for z in (.146,.166,.424,.442):
        r=.127-.049*z
        p.d.spindle(c,[(z,r),(z+.007,r)],BRASS,count=12,caps=0)
    for s in range(8):
        v=X*cos(s*pi/4)+Y*sin(s*pi/4)
        p.f.pipe(c+.117*v+.134*Z,c+.102*v+.454*Z,.0048,BRASS,count=5,caps=0)


def furnishings(b):
    p=b.part('室内 · 素卷与罩灯')
    rng=Random(1473)
    for k in (-1.,1.):
        shelf=Bay(V((5.612*k,-.5,0)),Y*k)
        stand(b,shelf,3.219,'东几' if k>0 else '西几')
        lamp(p,shelf.move(.341*k,-.041),.825)
        # Paper and cloth rolls on a small rack, kept clear of the
        # independent interactive table, book and teapot on the terrace.
        rack=shelf.move(-.702*k,0,.825)
        for run in (-1.,1.):
            rack.bar(p.d,run*.181,0,.07,.029,.352,.14,CINNABAR,direction=1,edge=.004)
            for y in (-.165,.165):
                rack.bar(p.d,run*.181,y,.096,.041,.028,.184,FRAME,direction=2,edge=.004)
        for j in range(5):
            c=rack(0,(j-1 if j<3 else j-3.5)*.098,.191 if j<3 else .277)
            r=rng.uniform(.041,.049)
            span=rng.uniform(.301,.38)
            p.d.spindle(c,[(-span,r),(-span+.018,r+.002),(span-.018,r+.002),(span,r)],
                         SHEAF if j in (1,3) else LINEN,axis=rack.u,count=10)
            for sign in (-1,1):
                p.f.pipe(c+rack.u*(sign*span),c+rack.u*(sign*(span+.041)),.017,CORE,count=8,caps=2)
                p.f.spindle(c,[(.216*sign-.005,r+.0035),(.216*sign+.005,r+.0035)],BAR,axis=rack.u,count=10,caps=0)
        # Offset shelves in the recess, separate from the window frame.
        frame=shelf.move(k*2.421,0.)
        # Open back. A central tongue and staggered dividers let both
        # the reader and people looking in from the water see the books.
        frame.bar(p.m,0,0,1.542,.048,.422,2.988,FRAME,direction=2,edge=.005)
        for q in (-1,1):
            frame.bar(p.d,.33*q,0,2.836,.025,.42,.462,FRAME,direction=2,edge=.004)
        for j,(a,c) in enumerate(((.139,.729),(1.206,1.774),(2.196,2.601))):
            frame.bar(p.d,.581*(-1 if j%2 else 1),.176,.5*(a+c),.073,.042,c-a,CORE,direction=2)
        for sign in (-1.,1.):
            frame.bar(p.m,.612*sign,0,1.536,.066,.507,3.017,OAK,edge=.009,direction=2)
        for z in (.132,.739,1.186,1.796,2.175,2.621,3.036):
            frame.bar(p.m,0,0,z,1.24,.553,.046,CORE,edge=.004)
        for j,z in enumerate((.764,1.211,1.821,2.201)):
            for kx in (-.261,.284):
                for i in range(2+j%2):
                    off=kx+rng.uniform(-.021,.021)
                    shelf_h=z+.033+i*.064
                    frame.bar(p.d,off,-.037,shelf_h,.376,.357,.058,LINEN)
                    frame.bar(p.f,off,-.037,shelf_h+.029,.382,.364,.008,SHEAF)
        b.cover.wall(frame(-.524),frame(.524),.313,.02,3.09)
    c=b.part('室内 · 天花板与穿枋')
    for level,w,d,lit in ((3.927,13.998,9.621,True),(7.426,12.61,8.498,False)):
        c.m.block((0,-.5,level),(w,d,.132),FRAME)
        for i in range(-13,14):
            x=i*w/27
            c.d.block((x,-.5,level-.071),(w/27-.009,d-.211,.022),rng.choice((FIR,ELM,OAK,CORE)),axis=1)
        for i in (-1.,1.):
            c.m.block((i*w*.161,-.5,level-.17),(.192,d-.16,.246),CORE,edge=.021)
            if lit:
                c.m.block((0,-.5+i*2.295,level-.145),(13.472,.213,.189),OAK,edge=.016)
                for j in range(5):
                    c.d.block(((j-2)*2.169,-.5+i*2.295,level-.246),(.473,.064,.033),STEEL,edge=.006)
                    c.m.block(((j-2)*2.169,-.5+i*2.294,level-.265),(.436,.049,.011),TUBES[(j+int(i))%3])


def hall():
    b=Building('ph-hall','平湖秋月 · 御书楼与月波亭花窗',DATUM,'f',
               shots=('O03','pinghu-windows','pinghu-fret','pinghu-maple'))
    fretwork(b)
    glazing(b)
    glazing(b,True)
    furnishings(b)
    # Keep the two outline pitches and three-bay survey. Each eave course
    # has a terminated roll and a shielded source on every other module.
    for tag,eave,w,d,rise,ratio,wall in (('下檐',4.047,17.6,12.223,2.128,.602,FRAME),
                                       ('上檐',7.572,15.81,10.92,2.82,.582,WALL)):
        gable(b,tag,(0,-.5,eave),(w*.5,d*.5),rise,.814,ratio,pitch=.254,pitch_a=.814,wall=wall,
              finish=FRAME,accent=CORE,sweep=.368,lit=True)
    for side in (-1.,1.):
        b.mark('原额匾轴 '+str(int(side)),(0,-.5-side*4.951,3.434))
    b.save('MoonHall.blend',(16.931,-16.745,6.832),(-.47,0.,3.669),39.)


if __name__=='__main__':
    terrace()
    hall()

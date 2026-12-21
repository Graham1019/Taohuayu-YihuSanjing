"""The stone roundel at Woxin Xiangyin. Dimensions in metres above y=1.155.
O10/T10 set the island axes. Attachment R04 supplies the reveal, slab rail
and tablet proportions. R07 is only a check on thickness and joinery."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
from math import acos
from woodshop import LIMEWASH,IRON,WALNUT,CHERRY,PIER

CHALK=coat('浅白罩面 | lime',0xe1dfd6,8,335,.84)
INK=coat('墨色勾字 | inscription',0x251f1b,4,336,.73)
CLOUD=coat('花岗岩框 | framing',0x665b50,4,335,.69)
LIP=coat('磨口 | polished',0x766956,4,335,.55)
WALL=coat('石框内壁 | reveal',0x81776a,4,335,.77)
GROUT=coat('麻刀灰 | mortar',0x43423e,4,335,.73)
SKIRT=coat('石踢脚 | wainscot',0x58554d,4,335,.61)
RAIL=coat('临水石栏 | limestone',0x938773,4,335,.71)
BLOCK=coat('匾心石片 | tablet',0xccc5b5,4,335,.78)
TILE=tuple(coat('青石板 %d'%(i+1),s,3,335,.47) for i,s in enumerate(
    (0x414553,0x424955,0x424855,0x454c59,0x404552,0x484f5b,0x444b52)))
NOSING=coat('沿阶 | coping',0x969187,4,335,.68)
WALE=coat('托梁 | tie',0x49332b,5,335,.65)
R=1.653
H=1.677
CLEAR=.776
FOOT=H-sqrt(R*R-CLEAR**2)
WIDTH=7.528/2
SILL=4.221
THICK=.385/2
GATE=2.764
PHI=-acos(CLEAR/R)
D=GATE*Y
def xz(x,z):return D+X*x+Z*z

def panel(c,points,uv,paint,rev=False,soft=False):
    ids=c.ring(points)
    if rev:ids.reverse();uv=list(reversed(uv))
    c.face(ids,uv,paint,soft)

def cut(c,side,outer,rho,base=0,end=0):
    # Sill to the springline of the roundel. Straight vertical jamb.
    x=side*(CLEAR+rho)
    return xz(x,base)+Y*end,xz(x,FOOT)+Y*end

def wall(p,col):
    shell=Clay()
    angles=[PHI+(pi-2*PHI)*i/96 for i in range(97)]
    corner=atan2(SILL-H,WIDTH)
    angles=sorted(angles+[corner,pi-corner])
    # Reach the side limits horizontally below the equator, avoiding
    # the singularity at the foot which subdivided the old sill.
    def limits(a):
        c=cos(a);s=sin(a)
        lo=xz(R*c,H+R*s)
        if s<=0:hi=xz(WIDTH*(1 if c>0 else -1),lo.z)
        else:
            r=min(WIDTH/max(abs(c),1e-8),(SILL-H)/s)
            hi=xz(c*r,H+s*r)
        return lo,hi
    outline=[(xz(CLEAR,0),xz(WIDTH,0))]+list(map(limits,angles))+[(xz(-CLEAR,0),xz(-WIDTH,0))]
    # Edge vertices hidden behind the architrave and end trim must not
    # interpolate their full contact shadow across metres of plaster.
    # The new quads also carry the broad, trowelled surface. Tighten the
    # grid around the return without changing the joint or clear width.
    n=24
    weights=[.5-.5*cos(pi*i/n) for i in range(n+1)]
    for sign in (-1,1):
        grid=[]
        for a,b in outline:
            row=[]
            for s in weights:
                point=a.lerp(b,s)
                x,z=point.x,point.z
                mask=ease(min(1.,s*7.,(1.-s)*7.,max(z,0.)*6.))
                swell=.0018*sin(4.7*x+.81*z)*cos(2.9*z+.6*x)+.00072*sin(4.39*z+9.95*x)
                row.append(point+sign*(THICK+mask*swell)*Y)
            grid.append(row)
        shell.patch(grid,CHALK,soft=True,flip=sign==1,uv=[[(v.x,v.z) for v in row] for row in grid])
    for i,((a,b),(f,g)) in enumerate(zip(outline,outline[1:])):
        for j,(v,u) in enumerate([(a,f),(g,b)]):
            d=(u-v).length
            ps=[v+q*THICK*Y for q in (-1,1)]+[u+q*THICK*Y for q in (1,-1)]
            panel(shell,ps,[(0,0),(THICK*2,0),(THICK*2,d),(0,d)],GROUT,True)
    # Articulated wall ends and the rubbed masonry skirting.
    for j in (-1,1):
        a=.5*(WIDTH+CLEAR+.109)
        shell.block(xz(j*(WIDTH-.038),SILL*.5),(.096,THICK*2+.046,SILL),SKIRT,edge=.01)
        for k in (-1,1):
            for i in range(3):
                w=(WIDTH-CLEAR-.105)/3
                t=CLEAR+.105+(i+.5)*w
                shell.block(xz(j*t,.129)+Y*(k*THICK),(w-.005,.068,.258),SKIRT,edge=.008)
            shell.block(xz(j*a,.258)+Y*(k*THICK),(WIDTH-CLEAR-.108,.078,.018),CLOUD,edge=.005)
    for i,v in list(enumerate(shell.vertices)):
        s=(1.-ease(min(1.,max(0.,v.z/.71))))
        shell.tints[i]=(1-.23*s,1-.246*s,1-.258*s)
    plaster=shell.make('10 · 粉墙与踢脚','lakeside/imprint-s',col,parent=p)
    plaster['surface_intervals']=n
    plaster['finish_note']='粉墙抹平的次级起伏与受光采样。圈口、沿脚与外边界不变。'

    c=Clay()
    # The entire reveal is stone. Section goes around the front and rear
    # edge rolls and returns through the mortar bed in the masonry.
    section=[(-.183,-.014),(.183,-.014),(.21,-.011),(.218,-.004),
             (.223,.009),(.223,.075),(.218,.083),(.214,.085),(.214,.104),
             (.211,.112),(.201,.117),(.19,.117),(.19,.001),(-.19,.001),
             (-.19,.117),(-.201,.117),(-.211,.112),(-.214,.104),(-.214,.085),
             (-.218,.083),(-.223,.075),(-.223,.009),(-.218,-.004),(-.21,-.011)]
    # The outside of the bow is a little wider at the haunch than the
    # tangential return at the foot. Morph over the first two voussoirs.
    def cross(a,q,z=None):
        x,k=q
        rim=V((cos(a),0,sin(a)))
        if z is not None:
            v=xz(CLEAR*(1 if cos(a)>0 else -1),z)
            rim=X*(1 if cos(a)>0 else -1)
        else:
            v=xz(R*cos(a),H+R*sin(a))
            r=ease(max(0.,min(1.,min(a-PHI,pi-PHI-a)/.299)))
            rim=r*rim+(1-r)*X*(1 if cos(a)>0 else -1)
        return v+rim*k+Y*x
    def span(rings,flipped=False):
        if flipped:rings=rings[::-1]
        # cross-section winding is Y by radial. At x=R, Y x X = -Z.
        c.sweep(rings[::-1],CLOUD,soft=True,caps=3)
    count=19
    for j in range(count):
        step=(pi-2*PHI)/count
        a=PHI+step*j+.00076;b=a+step-.00152
        span([[cross(a+(b-a)*s/7,q) for q in section] for s in range(8)])
    for i,a in enumerate([PHI,pi-PHI]):
        span([[cross(a,q,z) for q in section] for z in (.008,FOOT)],i==1)
    # Threshold and an internal stop. The tread is 19 mm above slate.
    c.block(D+Z*.006,(CLEAR*2+.194,.537,.026),LIP,edge=.006)
    ob=c.make('11 · 十九块券脸石与门槛','lakeside/imprint-m',col,parent=p,angle=38)
    ob['inner_radius']=R
    ob['ledge_h']=.019
    ob['reference']='R04 vertical returns, T10 portal and the three framed axes'


# Original stroke paths. The line breaks and stroke widths are editable.
# Right to left, five panels as in attachment R04. No raster image is projected.
STROKES={
'我':[[ (.34,.13),(.25,.205),(.153,.219)],
[(.062,.412),(.349,.38),(.848,.302)],
[(.292,.198),(.313,.638),(.289,.852),(.19,.789)],
[(.083,.692),(.342,.538),(.434,.475)],
[(.461,.09),(.497,.328),(.563,.594),(.688,.771),(.856,.856),(.874,.682)],
[(.785,.464),(.681,.594),(.555,.714),(.393,.819)],
[(.669,.115),(.787,.187)]],
'心':[[ (.115,.45),(.093,.58),(.046,.667)],
[(.313,.359),(.266,.585),(.288,.704),(.392,.783),(.552,.786),(.712,.732),(.683,.581)],
[(.411,.159),(.522,.271),(.549,.365)],
[(.765,.354),(.875,.453),(.926,.581)]],
'相':[[ (.067,.351),(.192,.335),(.449,.306)],
[(.295,.097),(.292,.442),(.286,.892)],
[(.272,.383),(.184,.555),(.065,.697)],
[(.309,.465),(.424,.561)],
[(.513,.24),(.523,.479),(.536,.863)],
[(.54,.261),(.793,.187),(.846,.209),(.821,.486),(.806,.846)],
[(.55,.431),(.737,.384)],
[(.556,.602),(.728,.551)],
[(.541,.768),(.792,.723)]],
'印':[[ (.372,.145),(.19,.247),(.142,.25)],
[(.141,.246),(.158,.688),(.386,.579)],
[(.17,.441),(.351,.379)],
[(.503,.225),(.801,.175),(.868,.207),(.821,.607),(.789,.646),(.707,.605)],
[(.515,.229),(.548,.574),(.526,.879)]],
'亭':[[ (.424,.054),(.561,.114)],[(.146,.207),(.511,.165),(.847,.143)],
[(.288,.283),(.326,.428)],[(.304,.297),(.673,.24),(.718,.261),(.669,.391)],
[(.318,.418),(.676,.379)],[(.163,.47),(.093,.607)],
[(.168,.501),(.75,.426),(.89,.448),(.809,.562)],
[(.295,.623),(.677,.561)],[(.523,.59),(.533,.774),(.486,.919),(.382,.846)]]}
def sign(p,col):
    c=Clay()
    base=xz(0,3.701)+Y*.213
    c.block(base,(2.211,.068,.512),CLOUD,edge=.009)
    for k in (-1,1):
        c.block(base+Z*.236*k+Y*.032,(2.207,.048,.041),SKIRT,edge=.006)
        c.block(base+X*1.08*k+Y*.032,(.047,.048,.441),SKIRT,edge=.006)
    for i in range(5):
        q=base+X*((i-2)*.421)
        c.block(q+Y*.036,(.419,.019,.427),BLOCK,axis=0,edge=.004,tex=(i*.17,i*.19))
    def tabletSize(c):
        c.vertices=[base+V((.957*(v.x-base.x),v.y-base.y,.886*(v.z-base.z))) for v in c.vertices]
    tabletSize(c)
    c.make('12 · 分格榜题','lakeside/imprint-m',col,parent=p)
    for index,title in enumerate('我心相印亭'):
        c=Clay()
        offset=base+Y*.046+X*((index-2)*.421)
        for j,stroke in enumerate(STROKES[title]):
            # Tapered inlaid strokes. Miter joins at the inside of a turn
            # are rounded rather than left as overlapping plane decals.
            pts=[offset+X*((.5-x)*.42)+Z*((.5-y)*.443) for x,y in stroke]
            for seg,(begin,end) in enumerate(zip(pts,pts[1:])):
                # Each lift turns the wrist independently. The elliptical
                # ink stops intersect below the top of the next downstroke.
                axis=(end-begin).normalized()
                w=.011+.0021*cos(3*j+1.47*seg)
                r0=w*(.62 if seg==0 else .91)
                r1=w*(.37 if seg==len(pts)-2 else .89)
                samples=[begin-axis*(r0*.83),begin-axis*(r0*.55),begin,
                         begin.lerp(end,.39)+axis.cross(Y)*.0013,end,end+axis*(r1*.64),end+axis*(r1*.97)]
                c.twig(samples,[.32*r0,.8*r0,r0,w,r1,.76*r1,.25*r1],INK,8,Y)
        # Leave 1.5-2.4 mm of filled lettering proud of the stone.
        c.vertices=[V((v.x,offset.y-.00045+(v.y-offset.y)*.169,v.z)) for v in c.vertices]
        tabletSize(c)
        c.make('13 · 榜题 · '+title,'lakeside/imprint-d',col,parent=p,angle=62)

def flagging(p,col):
    # Slabs have closed sides and a worn front arris. Original collision
    # plane at the slab crowns. Recessed bedding behind the joints.
    b=Clay()
    b.block((0,-.106,-.057),(15.77,8.626,.093),GROUT,edge=.006)
    b.make('20 · 台地卧浆','lakeside/imprint-s',col,parent=p)
    c=Clay();rnd=random.Random(1395)
    for j in range(11):
        step=8.626/11
        s=-4.207+(j+.5)*step
        edge=7.885
        points=[-edge]
        n=8 if j%2==0 else 9
        w=(2*edge-1.78)/n
        points.extend([-edge+.89+i*w for i in range(n+1)])
        points.append(edge)
        for i,(a,b) in enumerate(zip(points,points[1:])):
            t=NOSING if (j==10 or i in (0,n+1)) else rnd.choice(TILE)
            start=len(c.vertices)
            c.block(((a+b)*.5,-s,-.025),(b-a-.0065,step-.006,.05),t,
                   axis=0,edge=.005,tex=(1.59*rnd.random(),1.19*rnd.random()))
            for k in range(start,len(c.vertices)):
                v=c.vertices[k]
                wet=1.-ease(max(0.,min(1.,(abs(v.y-2.764)-.19)/.56)))
                wear=.065*exp(-.39*v.x*v.x)
                stain=.074*wet
                c.tints[k]=tuple(1.+wear*q-stain for q in (1.,1.12,1.158))
    paving=c.make('21 · 青石地坪 | 错缝','lakeside/imprint-m',col,parent=p)
    paving['slab_count']=sum(10+j%2 for j in range(11))
    d=Clay()
    # Short inner apron under the main girder. At grazing angles the old
    # exposed end-grain had no soffit behind it.
    for j in range(-19,20):
        x=.338*j
        for end in [-1,1]:
            lift=.192 if end>0 else 0.
            d.beam((x,2.49*end,4.142+lift),(x,3.67*end,4.031+lift),.074,.091,WALE,edge=.003)
    for s in [-1,1]:
        d.block((0,3.65*s,4.008+(.192 if s>0 else 0.)),(13.385,.093,.145),WALE,edge=.007)
    d.make('22 · 副檐口与椽尾','lakeside/imprint-d',col,parent=p)


def barrier(p,col):
    m=Clay();d=Clay()
    xs=(-7.7695,-5.064,-2.81,-1.01,1.01,2.81,5.064,7.7695)
    origin=-4.279*Y
    for i,x in enumerate(xs):
        q=origin+X*x
        m.block(q+Z*.335,(.193,.212,.686),RAIL,edge=.007)
        m.block(q+Z*.638,(.215,.227,.091),SKIRT,edge=.009)
        m.block(q+Z*.687,(.228,.229,.027),RAIL,edge=.006)
        # The two posts framing the southern tower have ribbed, bud-like
        # finials in R04. Segment count and reverse face are inferred.
        def ribs(v,k,a):
            b=(.5+.5*cos(12*a))**2
            return v-(v-v.z*Z).normalized()*b*.0085*(1 if 6<=k<=10 else .13)
        d.spin([(.103,.687),(.115,.704),(.112,.716),(.091,.726),
                (.089,.749),(.1,.758),(.103,.772),(.103,.798),(.096,.835),
                (.078,.853),(.037,.867),(.016,.868)],RAIL,48,origin=q,adjust=ribs)
        if i==7:continue
        w=xs[i+1]-x
        centre=q+X*(w*.5)
        m.block(centre+Z*.152,(w-.189,.204,.315),SKIRT,edge=.009)
        m.block(centre+Z*.326,(w-.177,.23,.044),RAIL,edge=.007)
        m.block(centre+Z*.595,(w-.184,.166,.102),RAIL,edge=.009)
        d.block(centre+Z*.548,(w-.184,.152,.027),CLOUD,edge=.004)
        # A single shaped baluster supports the handrail across a 2 m bay.
        count=2 if w>2.152 else 1
        for j in range(count):
            a=q+X*((j+1)*w/(count+1))
            for z,u,v,h in [(.36,.31,.177,.036),(.385,.245,.159,.022),(.413,.113,.122,.05),
                     (.441,.17,.129,.033),(.469,.253,.139,.027),(.5,.475,.16,.043),
                     (.524,.584,.151,.029)]:
                d.block(a+Z*z,(u,v,h),RAIL,edge=.004)
            for s in [-1,1]:
                d.beam(a+X*(.077*s)+Z*.414,a+X*(.204*s)+Z*.507,.046,.059,RAIL,edge=.003)
                d.bead(a+X*(.212*s)+Z*.474,(.043,.073,.026),RAIL,9,4)
    m.make('30 · 栏额与立柱','lakeside/imprint-m',col,parent=p)
    d.make('31 · 瓜棱柱头与托花','lakeside/imprint-d',col,parent=p)

if __name__=='__main__':
    new_file('我心相印亭 · 框景')
    frame=group('00 · 我心相印亭')
    p=datum('WL1 | woxin',frame)
    p['east_south']=(-463.463,548.53)
    p['axis']=(.836,.5487)
    p['floor']=1.155
    p['uncertainty']='圈口、脚宽、柱头来自 R04 的图面比例。题字为独立笔画练习，非拓片。'
    wall(p,group('01 · 月门'))
    sign(p,group('02 · 石榜'))
    flagging(p,group('03 · 台面'))
    barrier(p,group('04 · 望柱'))
    save_file(workspace()/'Imprint.blend',(.28,10.22,1.62),(0,2.76,2.02),32.)

"""Willow gate. Pale composite stone, tiled eaves and illuminated horizontal crest."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from random import Random
from atelier import *
from gablework import gable

REF=Datum((810.5,354.8),(.135,.991),1.2679731)
PIERS=(-9.414,-6.228,-2.986,2.986,6.228,9.414)
LIMESTONE=Finish('Champagne | 浅赭石柱',0xE0BE8B,STONE,.68)
LIGHTSTONE=Finish('Buff | 浅色石作',0xE4CD9C,STONE,.65)
RUSSET=Finish('Cinnamon | 赭石托',0xAA784C,STONE,.76)
FACING=Finish('Apron | 梁面赭色护层',0xCA9A71,STONE,.78)
SPANDREL=Finish('Apricot | 枋木',0xC69160,LACQUER,.57)
RIB=Finish('Dressed | 檐口浅石',0xC69D6F,STONE,.79)
DRIP=Finish('Drip | 滴沿',0x857966,STONE,.81)
SHOULDER=Finish('Verge | 脊脚',0xD8B582,STONE,.73)
SCREW=Finish('Washer | 紧固件',0x6B5842,BRONZE,.55)
BULB=Finish('Glass | 罩内暖光',0xFFDDA1,LANTERN,.56)
BEVEL=Finish('Glow | 黄铜灯壳',0xBC9B68,BRONZE,.41)
TOP=Finish('Crest | 白石脊',0xF0E3C7,STONE,.63)
BROWN=Finish('Dark moulding | 赭褐',0x7A4D31,WOOD,.62)
MORTAR=Finish('Bed | 坐浆',0x776952,STONE,.89)


def tapered(stock,foot,points,paint,texture):
    rings=[]
    # Extra sections do not alter the taper. They keep the up- and
    # down-beams local on long faces instead of smearing corner values.
    from math import ceil
    for a,c in zip(points,points[1:]):
        n=max(1,ceil((c[0]-a[0])/.296))
        for j in range(n):
            h,w,d,r=[u+(v-u)*(j/n) for u,v in zip(a,c)]
            rings.append([foot(x,y,h) for x,y in profile(w,d,r)])
    h,w,d,r=points[-1]
    rings.append([foot(x,y,h) for x,y in profile(w,d,r)])
    # Local y points outwards, so reverse the section winding.
    stock.sweep([list(reversed(points)) for points in rings],paint,tex=texture)


def shoulder(b,label,row,index):
    p=b.part(label+' · 托座')
    light=b.part(label+' · 束光与端部')
    for sign in (-1,1):
        # The underside of the bracket is eased near the joint and should
        # not read as a solid diagonal slab. Step a pin under each horn.
        outline=[(.152,4.178),(.323,4.236),(.371,4.31),(.46,4.364),(.506,4.446),
                 (.793,4.514),(.873,4.58),(.873,4.724),(.143,4.724)]
        p.m.carved([row(x*sign,0,z) for x,z in outline],row.n,.396,RUSSET)
        row.bar(p.d,.643*sign,0,4.663,.552,.461,.187,LIMESTONE,edge=.016)
        row.bar(p.d,.618*sign,.012,4.775,.603,.474,.063,SHOULDER,edge=.007)
        # Short mortise visible in the outer face of the shoulder.
        row.bar(p.f,.676*sign,.235,4.671,.116,.026,.061,RUSSET,edge=.006)
        p.f.pipe(row(.686*sign,.237,4.671),row(.686*sign,.258,4.671),.013,SCREW,count=7)
    row.bar(p.m,0,0,4.446,.664,.658,.144,RIB,edge=.019)
    row.bar(p.m,0,.044,4.663,.346,.897,.366,LIMESTONE,edge=.023,direction=1)
    row.bar(p.m,0,.318,4.839,.411,1.753,.237,LIGHTSTONE,direction=1,edge=.013)
    # Exposed tail under a tenoned second bearer. Bolt the recessed
    # downlight into a pocket behind the chamfered lip.
    points=[(.244,4.396),(.468,4.48),(.719,4.712),(1.046,4.716),
            (1.103,4.756),(1.103,4.814),(.282,4.814)]
    p.d.carved([row(0,a,z) for a,z in points],row.u,.25,RIB)
    row.bar(p.d,0,1.196,4.842,.339,.035,.177,SHOULDER,edge=.014)
    row.bar(p.f,0,1.217,4.842,.184,.029,.082,RIB,edge=.012)
    for s in (-1.,1.):
        row.bar(p.d,.168*s,.835,4.723,.044,.533,.027,RUSSET,direction=1,edge=.005)
    row.bar(light.m,0,.96,4.714,.284,.333,.029,SCREW,edge=.005)
    row.bar(light.m,0,.968,4.694,.246,.277,.018,BULB,edge=.005)
    # A backplate, twin directional apertures and an opaque brass hood.
    # Outside the drip edge of the piers, both ends illuminate the actual
    # shaft. The dark face between the two stays visible from the avenue.
    row.bar(light.m,0,.288,3.555,.307,.143,.408,MORTAR,edge=.014)
    row.bar(light.m,0,.461,3.555,.324,.251,.332,IRON,edge=.017)
    for sign in (-1.,1.):
        z=3.555+.192*sign
        row.bar(light.m,0,.467,z,.285,.208,.038,BULB,edge=.007)
        row.bar(light.d,0,.582,z,.313,.023,.041,SCREW,edge=.004)
        row.bar(light.d,0,.344,z,.304,.036,.037,BEVEL,edge=.007)
        for sx in (-1.,1.):
            row.bar(light.f,.147*sx,.467,z-.008*sign,.018,.218,.046,SCREW,edge=.002,direction=1)
            row.bar(light.f,.123*sx,.594,z-.081*sign,.011,.009,.012,BEVEL)
    row.bar(light.d,0,.589,3.555,.15,.012,.118,SCREW,edge=.005)
    # Flush inset projector aimed back at the stone, clear of the
    # incoming foot path. The metal grate is outside the optical axis.
    ground=row(0,.757,.012)
    light.m.spindle(ground,[(0,.178),(.008,.181),(.015,.169)],SCREW,count=16)
    light.m.spindle(ground,[(.015,.147),(.02,.146)],BULB,count=16,caps=2)
    for i in (-3,-2,2,3):
        row.bar(light.f,.047*i,.757,.036,.008,.312-.034*abs(i),.006,IRON,direction=1)



def pier(b,row,label,index):
    p=b.part(label+' · 十二柱与柱脚')
    offset=(.779*index,.34*index)
    tapered(p.s,row,[(.003,.647,.641,.014),(.086,.651,.638,.019),(.141,.585,.55,.016),
                     (1.071,.551,.53,.011),(3.791,.488,.463,.01),(4.539,.486,.449,.012)],LIMESTONE,offset)
    row.bar(p.m,0,0,.068,.712,.669,.108,LOWER,edge=.018)
    row.bar(p.d,0,0,.118,.659,.62,.052,RIB,edge=.006)
    row.bar(p.d,0,0,.155,.588,.552,.024,DRIP,edge=.004)
    b.cover.wall(row(),row(),.318,0.,4.816)
    shoulder(b,label,row,index)


LOWER=Finish('Granite | 柱基毛石',0xB1AA92,STONE,.75)


def lintel(b,u,label):
    line=Bay(V(),u).move(0,2.036)
    p=b.part(label+' · 横断梁')
    for i,x in enumerate(PIERS):pier(b,line.move(x),label,i)
    # Seams fall over the heads. Visible shell on a continuous structural spine.
    line.bar(p.s,0,0,4.094,21.904,.457,.487,RUSSET)
    joints=(-10.971,)+PIERS+(10.971,)
    for i,(x,k) in enumerate(zip(joints,joints[1:])):
        length=k-x
        mid=.5*(k+x)
        for sign in (-1.,1.):
            # The warmer stone facing has a shallow returned lip. Keep a
            # continuous face with intermediate sections across lamp pools.
            n=max(4,round(length/.456))
            rings=[]
            for j in range(n+1):
                xx=mid+(length-.012)*(j/n-.5)
                rings.append([line(xx,.247*sign-y,4.094+z) for y,z in profile(.061,.524,.007)])
            p.m.sweep(rings,FACING,tex=(i*.697,sign*.191))
            line.bar(p.d,mid,.25*sign,3.841,length-.014,.088,.032,RIB,edge=.006)
            line.bar(p.d,mid,.221*sign,4.346,length-.016,.077,.054,LIGHTSTONE,edge=.006)
        line.bar(p.m,mid,0,4.961,length-.012,.506,.228,SHOULDER,edge=.017)
        line.bar(p.d,mid,0,4.849,length-.012,.526,.044,RIB,edge=.006)
        if length<1.68:
            line.bar(p.m,mid,0,4.957,length+.184,.454,.175,RUSSET,edge=.011)
        if i==3:
            # Anchor the in-engine calligraphy to a recessed mounting, retaining
            # its original slab and size. No replacement text is generated.
            line.bar(p.m,0,.239,4.423,3.817,.092,.991,BROWN,edge=.028)
            for sign in (-1,1):
                line.bar(p.d,.99*sign,.177,4.61,.147,.182,.636,RUSSET,edge=.011,direction=2)
                downwash(p,line,.928*sign,.406,4.932,.339,.05)
            b.mark(label+' · 原匾锚点',line(0,.309,4.423))

def eaves(b):
    # At O05 the pale ridge is continuous. Four cream returns, two on
    # each side of the centreline, land above the grey tiled slopes.
    gable(b,'门楼',V((0.,0.,5.131)),(11.687,3.3575),.911,.125,.428,pitch=.225,
          wall=SHOULDER,finish=RIB,accent=RUSSET,edge=PLATES[3],spine=False,sweep=.071)
    p=b.part('脊顶 · 浅色横梁及四条压带')
    # Break the long bearing into continuous sections so the lighting
    # from the ridge projectors can fall off between luminaires.
    rings=[]
    for i in range(50):
        x=19.722*(i/49-.5)
        shape=profile(.697,.524,.024)
        shape[7:7]=[(-.3485,z) for z in (.147,.066,-.052,-.118)]
        shape[3:3]=[(.3485,z) for z in (-.118,-.052,.066,.147)]
        rings.append([V((x,y,6.266+z)) for y,z in shape])
    p.s.sweep(rings,TOP,caps=0)
    for i in (0,-1):
        pts=rings[i] if i<0 else rings[i][::-1]
        centre=V((pts[0].x,0.,6.266))
        for j,v in enumerate(pts):
            q=[v,pts[(j+1)%len(pts)],centre]
            p.s.face(tuple(p.s.ring(q)),[(w.y,w.z) for w in q],TOP)
    p.m.block((0,0,6.517),(19.769,.723,.057),LIGHTSTONE,edge=.019)
    p.m.block((0,0,6.018),(19.718,.741,.083),DRIP,edge=.011)
    for sign in (-1.,1.):
        row=Bay(V(),sign*X)
        row.bar(p.d,0,.358,6.408,19.677,.026,.028,SHOULDER,edge=.004)
        row.bar(p.d,0,.346,6.111,19.689,.047,.064,RIB,edge=.006)
        # The real shoulder strips descend with the fall of the roof.
        for i,x in enumerate((-8.968,-3.698,3.698,8.968)):
            side=1 if x>0 else -1
            pts=[row(x+side*.182*t,.291+2.57*t,6.293-.93*t+.134*t*t) for t in (.0,.19,.41,.65,.81,1.)]
            # Individual bed to the fall of the adjacent tiles. Thin
            # white strips alone leave a gap above the concave tile pan.
            seat=list(pts)
            for j,t in reversed(tuple(enumerate((.0,.19,.41,.65,.81,1.)))):
                y=.291+2.57*t
                f=1.-y/3.3575
                z=5.131+.911*f*(.485+.515*f)-.021
                seat.append(row(x+side*.182*t,y,z))
            p.m.carved(seat,row.u,.297,RIB)
            bowed(p.m,pts,.348,.279,LIGHTSTONE,sign*X,.013)
            bowed(p.d,[q+Z*.139 for q in pts],.364,.041,TOP,sign*X,.008)
            for k in (-1,1):
                bowed(p.d,[q+X*.161*k-Z*.072 for q in pts],.042,.078,SHOULDER,sign*X,.005)
            h=pts[-1]
            p.d.block(h-Z*.085,(.366,.158,.221),RIB,edge=.013)
            p.f.block(h-Z*.077+row.n*.083,(.221,.023,.127),SHOULDER,edge=.011)
        # Recessed strip below the crest. Each light faces the top
        # stone. The outer baffle shields its lamp from a low observer.
        # Cut the fittings short of each cap strap. Pair the ledgers
        # with shoes set into the actual angle of the adjoining tiles.
        for low,high,count in ((-8.719,-3.974,5),(-3.429,3.429,7),(3.974,8.719,5)):
            pitch=(high-low)/count
            for i in range(count):
                x=low+pitch*(i+.5)
                row.bar(p.d,x,.655,6.034,pitch-.019,.221,.093,MORTAR,edge=.004)
                row.bar(p.m,x,.608,6.096,pitch-.09,.139,.036,BULB,edge=.005)
                row.bar(p.d,x,.738,6.113,pitch-.018,.013,.071,DRIP)
                for side in (-1,1):
                    row.bar(p.d,x+(.5*pitch-.022)*side,.642,6.094,.017,.238,.103,MORTAR,direction=1)
                    row.bar(p.d,x+(.5*pitch-.086)*side,.656,5.884,.059,.217,.228,SCREW,direction=1)
        # Paired washers behind the apron of the first tile course.
        # The upper diffuser points up the pitch, with dark end returns.
        for j in range(-15,16):
            x=j*.659
            if 3.45<abs(x)<4.16 or 8.72<abs(x)<9.51:continue
            row.bar(p.d,x,3.117,5.229,.517,.124,.021,DRIP)
            row.bar(p.m,x,3.111,5.253,.476,.084,.021,BULB)
            row.bar(p.d,x,3.181,5.254,.521,.013,.053,MORTAR)
            for k in (-1.,1.):
                row.bar(p.d,x+.247*k,3.121,5.244,.015,.122,.054,RIB,direction=1)
                row.bar(p.f,x+.211*k,3.125,5.179,.044,.081,.093,SCREW,direction=1)
    c=b.part('檐底 · 托梁与格槽')
    c.s.block((0,0,5.166),(20.794,4.747,.184),RIB)
    c.m.block((0,0,5.258),(20.821,4.765,.047),MORTAR)
    for i in range(-15,16):
        c.m.block((i*.656,0,5.077),(.646,3.78,.046),LIMESTONE if i%3 else LIGHTSTONE,axis=1)
        c.d.block((i*.656+.324,0,5.043),(.034,3.78,.043),RIB,axis=1,edge=.008)
    for x in PIERS:
        c.m.block((x,0,4.857),(.413,3.821,.343),RIB,edge=.012)
        c.d.block((x,0,4.709),(.43,3.842,.076),LIGHTSTONE,edge=.009)
        for sign in (-1,1):
            c.d.block((x,1.592*sign,4.538),(.36,.542,.291),RUSSET,edge=.022)
            c.d.block((x,1.702*sign,4.352),(.461,.492,.126),SPANDREL,edge=.011)
    for sign in (-1.,1.):
        c.m.block((0,sign*1.746,4.937),(21.995,.172,.194),SPANDREL,edge=.013)
        c.d.block((0,sign*3.259,5.013),(14.301,.093,.086),BROWN,edge=.009)
        c.f.block((0,sign*3.285,4.965),(12.831,.06,.016),RUSSET)


def paving(b):
    p=b.part('踏面 · 通道接缝与雨沟')
    rng=Random(9027)
    zs=(-3.395,-2.544,-1.647,-.857,-.081,.739,1.623,2.524,3.395)
    for j,(z,k) in enumerate(zip(zs,zs[1:])):
        for side in (-1,1):
            p.m.block((side*2.455,-.5*(z+k),-.013),(.249,k-z-.011,.053),DRIP,axis=1)
            p.d.block((side*2.356,-.5*(z+k),.006),(.041,k-z-.011,.023),MORTAR)
        for left,right,n in ((-11.562,-2.581,10),(-2.33,2.33,5),(2.581,11.562,10)):
            step=(right-left)/n
            for i in range(n):
                x=left+step*(i+.5)
                p.d.block((x,-.5*(z+k),-.014),(step-.01,k-z-.009,.05),rng.choice(PAVERS),
                          edge=.004,tex=(rng.random()*3,rng.random()*7))
        if j in (0,7):
            for x in (-2.458,2.458):
                p.d.block((x,-.5*(z+k),.011),(.161,.445,.012),IRON)
                for i in range(-4,5):
                    p.f.block((x,-.5*(z+k)+i*.049,.016),(.145,.022,.014),SCREW,edge=.002)


def build():
    b=Building('liulang','柳浪闻莺 · 石门楼',REF,'f',shots=('liulang-walk',))
    lintel(b,X,'内')
    lintel(b,-X,'外')
    eaves(b)
    paving(b)
    b.mark('步面由原程序 y=baseHeight+.165 保持',(0,0,0))
    b.save('WillowGate.blend',(-8.131,20.826,4.315),(-.026,0.,3.186),33.)


if __name__=='__main__':build()

"""West lake stage row. Shapes interpreted from the lower crop of 1604.
Axle is +X. -Y points toward the audience. Height is measured above WL1 water.
Three head variants share the rectangular foot and cable entries.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
def mat(n,c,i,r=.48):return coat(n,c,9,i,r)
iron=mat('覆漆 · 黑青',0x273238,471)
paint=mat('转座 · 反光边',0x3c5057,472,.35)
rubber=mat('胶套与电缆',0x161d1e,473,.73)
shadow=mat('内筒',0x11171a,473,.88)
chrome=mat('螺帽',0x918f82,474,.33)
disc=mat('冲压铝',0x626f6f,474)
socket=mat('插头 · 蓝绝缘',0x345d7a,475,.58)
amber=mat('锈斑',0x75472a,475,.58)
outer=mat('机身 · 冷漆',0x203339,476,.41)
tube=mat('机身 · 炭黑',0x192429,476,.32)
glass=mat('观察窗',0x122320,477,.36)
led=coat('透镜与洗墙灯',0xd5e5e6,12,232,.24)
lens=mat('蓝膜 · 透镜内沿',0x13525b,478,.22)
walk=mat('伸缩板 · 防滑',0x606762,231,.63)
solder=mat('铜接头',0x937860,475)
steel=mat('锌钢支承',0x4c5452,471)
grades=(.729,.784,.666)
heights=(.694,.691,.676)
shift=(0.,.011,-.009)
def p(x,s,h):return V((x,-s,h))
def hanger(level,i):
    high=level==0
    middle=level<=1
    n=(24,12,8,6)[level]
    axle=heights[i];a=grades[i]
    side=shift[i]
    pivot=Z*axle+X*side
    body=Clay();link=Clay();yoke=Clay();optics=Clay()
    # Machined base plate, slip ring, curved toes and fan grille.
    body.block(Z*.132,(.475,.345,.052),iron,edge=.014 if middle else 0)
    if middle:
        for s in [-1.,1.]:
            body.block(X*s*.208+Z*.11,(.093,.394,.019),rubber,edge=.006)
        outline=[(-.234,.154),(.234,.154),(.234,.211),(.193,.241),(.114,.251),
                 (.103,.277),(-.104,.277),(-.121,.251),(-.191,.246),(-.234,.204)]
        body.carved([p(x,0,z) for x,z in outline],Y,.327,outer)
        body.block(p(0,.163,.207),(.218,.018,.074),rubber,edge=.006)
        body.block(p(.017,.173,.208),(.127,.006,.048),glass,edge=.003)
        for k in [-1,1]:
            for m in range(4):
                q=p(k*.148,.17,.167+.017*m)
                link.block(q,(.054,.021,.007),shadow,edge=.0016)
        if high:
            for k in range(4):
                x=-.069+k*.034
                link.pipe(p(x,.169,.199),p(x,.183,.199),.008,disc if k!=3 else amber,count=9)
            for k in [-1,1]:
                for t in [-1,1]:
                    at=p(k*.205,t*.182,.118)
                    link.spin([(.019,0.),(.019,.004),(.013,.005),(.012,.018)],chrome,6,origin=at)
            for k in range(9):
                q=p(.231,-.077+.021*k,.175)
                link.block(q,(.009,.011,.026),rubber,edge=.002)
    else:body.block(Z*.199,(.45,.313,.114),iron)
    if level<=2:
        body.spin([(.124,.241),(.125,.267),(.113,.271),(.113,.293)],paint,n)
        body.block(p(side,0.,.299),(.431,.163,.061),iron,edge=.011 if middle else 0)
    for s in (-1,1):
        x=s*.186+side
        if middle:
            shape=[(-.107,.287),(.114,.287),(.127,.32),(.083,axle+.018),
                   (.069,axle+.057),(.036,axle+.084),(-.037,axle+.084),
                   (-.063,axle+.062),(-.082,axle+.013)]
            yoke.carved([p(x,t,z) for t,z in shape],X,.063,iron)
            q=p(x,0,axle)
            yoke.spin([(.059,-.057),(.061,.031),(.068,.035),(.067,.049),(.048,.052)],
                 paint,n,origin=q,axis=X*s,u=Y)
            yoke.spin([(.028,.046),(.028,.057),(.019,.063)],disc,8,origin=q,axis=X*s,u=Y)
            link.beam(p(x+.031*s,-.061,.355),p(x+.031*s,-.038,axle-.047),
                      .015,.008,paint,across=Y,edge=.002)
            if high:
                lip=[(-.08,.316),(.092,.316),(.068,.502),(.021,axle-.08),(-.059,axle-.119)]
                yoke.carved([p(x+.031*s,t,z) for t,z in lip],X,.009,paint)
                for j in range(6):
                    a0=j*tau/6
                    at=q+X*s*.048+.055*(Z*cos(a0)+Y*sin(a0))
                    link.pipe(at,at+X*s*.006,.005,chrome,count=6)
                link.spin([(.01,.057),(.01,.064)],shadow,6,origin=q,axis=X*s,u=Y)
        else:
            yoke.block(p(x,0.,.5*(axle+.33)),(.071,.145,axle-.211),iron)
    if level==3:
        body.block(Z*.246,(.44,.187,.113),iron)
    direction=-Y*cos(a)+Z*sin(a)
    sidewall=direction.cross(X)
    if middle:
        profile=[(.078,-.249),(.107,-.236),(.126,-.181),(.135,-.124),(.134,-.058),(.148,-.046),
                 (.149,.09),(.136,.114),(.13,.166),(.124,.218),(.118,.224)]
        optics.spin(profile,outer,n,origin=pivot,axis=direction,u=X)
        def collar(t,length,r,m):
            lip=min(.005,length*.23)
            optics.spin([(r-.006,t),(r,t+lip),(r,t+length-lip),(r-.004,t+length)],
                        m,n,origin=pivot,axis=direction,u=X)
        collar(-.229,.021,.118,tube)
        collar(.038,.106,.151,paint if i==1 else tube)
        collar(.185,.039,.132,iron)
        steps=7 if high else 3
        for j in range(steps):
            z=-.176+j*(.131/steps)
            collar(z,.008 if high else .014,.137+(.006 if j>2 else 0.),tube)
        if high:
            for j in range(10):
                along=X*cos(tau*j/10)+sidewall*sin(tau*j/10)
                at=pivot+along*.148+direction*.099
                link.spin([(.011,-.004),(.012,.005),(.009,.006)],shadow,8,origin=at,axis=along,u=direction)
            for j in range(8):
                along=X*cos(tau*j/8)+sidewall*sin(tau*j/8)
                at=pivot+along*.106+direction*.244
                link.pipe(at-.006*direction,at+.006*direction,.006,chrome,count=6)
            # Looped cable at the rear, plus strain relief boots.
            path=[pivot-direction*.228+X*.036,pivot-direction*.27+X*.038,p(x*.72,-.22,.467),
                   p(x*.81,-.183,.376),p(x*.88,-.115,.353),p(x*.96,-.038,.361)]
            link.twig(path,.008,rubber,count=6,up=Y)
            link.pipe(pivot-direction*.192+X*.036,path[1],.016,iron,count=9)
        optics.spin([(.127,.216),(.133,.223),(.132,.238),(.126,.244),(.097,.244),
                     (.091,.241,lens),(.091,.22),(.116,.216)],rubber,n,
                     origin=pivot,axis=direction,u=X,cap=0,cyclic=True)
        optics.spin([(.096,.223),(.094,.227),(.079,.231),(.047,.234),(.021,.235)],led,n,
                    origin=pivot,axis=direction,u=X)
        if high:
            optics.spin([(.082,.225),(.082,.231),(.078,.232),(.078,.225)],lens,n,
                        origin=pivot,axis=direction,u=X,cap=0,cyclic=True)
    else:
        yoke.pipe(p(side-.212,0.,axle),p(side+.212,0.,axle),.046,iron,count=6)
        optics.spin([(.094,-.242),(.146,-.087),(.145,.126),(.123,.241)],
                    outer,n,origin=pivot,axis=direction,u=X)
        optics.pipe(pivot+direction*.237,pivot+direction*.243,.087,led,count=n)
    return [(body,'座'),(yoke,'吊架'),(optics,'镜组')]+([(link,'轴盖与尾缆')] if middle else [])

def heads(folder):
    new_file('水上灯排 · 轴座与透镜')
    for i in range(3):
        label='A B C'.split()[i]
        g=group('灯 '+label)
        mark=datum('轴座 '+label,g,((i-1)*.91,0,0))
        mark['pitch_radians']=grades[i];mark['height_m']=heights[i]
        mark['survey']='取自 1604 的轮廓与相对节距，细部和姿态为推断。'
        for l in range(4):
            for obj,name in hanger(l,i):
                code=f'lakeside/fixture-{i}-{l}'
                hide_proxies(obj.make(f'{label} · {name} {l}',code,g,parent=mark),l)
    save_file(folder/'MovingHead.blend',(1.526,-3.721,1.784),(.03,0.,.487),56.)
if __name__=='__main__':heads(workspace())

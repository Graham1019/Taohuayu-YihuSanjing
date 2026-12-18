"""Compacted verge at the six-sided Hongchun stele. All distances in metres."""
from atelier import Sheet,V,Z,orient,smooth,unit,gold
from math import pi,tau,sin,cos,tan
from random import Random
KEYS=['rootwash','pebbles','plantain','wireleaf']
LABELS={'rootwash':'柱脚 · 夯土与浅苔','pebbles':'沟沿 · 碎花岗','plantain':'小径 · 阔叶地被','wireleaf':'树荫 · 龙须'}
EVIDENCE='SF-03. The existing six-sided foundation has a 1.970 m apothem. Soil and herb cover are interpretations, not a surveyed footprint.'

def apron(lod):
    # Constant inradius at the masonry, a separate wavy edge disappearing
    # below the grass. Restrict the highest point below the marble lip.
    sh=Sheet(1)
    sides=(73,47,25,13,7)[lod]
    rings=(11,8,5,3,2)[lod]
    rows=[]
    for j in range(rings+1):
        t=j/rings
        row=[]
        for i in range(6*sides):
            phi=(i//sides+.5)*pi/3.
            n=orient(phi)
            u=(i%sides)/sides*2.-1.
            p=n+Z.cross(n)*(u*tan(pi/6))
            a=tau*i/(6*sides)
            grain=sin(17*a+.183*cos(8*a))
            parcel=.493+.207*sin(a*4+.798)+.12*cos(11*a-.499)+.067*grain
            lip=.209+.408*parcel+.056*cos(23*a)+.043*cos(49*a)+.032*sin(67*a)
            advance=t*(lip+.019)+.014*t*(1.-t)*sin(78*a+3*t)
            p*=1.97-.031+advance
            side=cos(33*a-.611*t)*sin(19*a+2.871*t)
            speck=sin(97*a-.841*t)*cos(12*t+37*a)
            grade=(.021+.024*parcel-.012*abs(u))*(1.-t**.764)
            grade+=.0052*side+.0045*speck+.004*sin(9*a+7.*t)
            grade-=.019*smooth(.813,1.,t)
            wet=.752+.163*parcel+.092*side+.061*speck
            # The outer fringe uses the same turf pigment and the same
            # metre-space shader as the actual neighbouring ground.
            track=smooth(.193,.715,t+.112*side+.143*grain)
            x,z=-2589.414+p.x,-545.936-p.y
            relief=sin(x*.018+z*.012)*sin(z*.027-x*.011)
            detail=sin(x*.34-z*.14)*sin(z*.46+x*.21)
            turf=V((.32,.406,.196))*(1.+.033*detail+.061*relief)
            color=(V((.312,.212,.124))*wet).lerp(turf,track)
            row.append(sh.v(p+Z*grade,color,(p.x,p.y),0))
        if rows:
            old=rows[-1]
            for i in range(len(row)):
                sh.face(old[i-1],row[i-1],row[i],old[i])
        rows.append(row)
    return sh

def grit(lod):
    sh=Sheet(15)
    profiles=[(-.048,-.012,.038,.031,.023),(.061,.014,.024,.041,.019),
              (-.006,.042,.027,.022,.013),(.036,-.049,.024,.016,.009),
              (-.071,.056,.016,.018,.009),(.004,-.011,.011,.014,.009),
              (.094,-.029,.012,.011,.008),(-.109,.023,.014,.009,.008)]
    bands=((-1.,.46),(-.43,.947),(.17,1.),(.529,.912),(.731,.728),(.922,.38))
    keep=((0,1,2,3,4,5),(0,2,4,5),(0,2,4),(0,2,4),(0,4))[lod]
    for j,(x,y,w,d,h) in enumerate(profiles[:(8,7,6,4,3)[lod]]):
        phi=j*gold
        tint=V(((.459,.436,.402),(.348,.326,.276),(.647,.641,.562),(.391,.327,.261))[j%4])
        n=(12,9,7,5,4)[lod]
        old=None
        for k in keep:
            z,r=bands[k]
            row=[]
            for i in range(n+1):
                a=tau*i/n
                m=r*(.936+.117*sin(3*a+phi)+.083*cos(5*a-phi+z*.264))
                p=V((x+w*(m*cos(a)+.041*z),y+d*m*sin(a),h*(z+.112*sin(a+phi)+.089*cos(3*a+.37))))
                row.append(sh.v(p,tint*(.807+.182*z+.061*sin(5*a+phi)),(a*w,h*z),241))
            if old:
                for i in range(n):sh.face(old[i],old[i+1],row[i+1],row[i])
            old=row
        top=sh.v((x+.063*w,y-.057*d,h*1.074),tint*1.083,(pi*w,h*1.294),241)
        for i in range(n):sh.face(top,old[i],old[i+1])
    return sh

def herb(lod,broad):
    sh=Sheet(47)
    amount=((13,10,7,5,4) if broad else (46,27,15,9,6))[lod]
    step=((9,6,4,2,2) if broad else (7,5,4,3,2))[lod]
    crease=((6,4,2,2,1) if broad else (2,2,1,1,1))[lod]
    for j in range(amount):
        rng=Random(88267+j*79)
        angle=gold*j+rng.uniform(-.237,.301)
        u=orient(angle)
        v=Z.cross(u)
        reach=rng.uniform(.052,.153) if broad else rng.uniform(.083,.211)
        peak=rng.uniform(.046,.119) if broad else rng.uniform(.152,.284)
        root=u*(rng.uniform(.001,.012) if broad else rng.uniform(.009,.048))
        width=rng.uniform(.016,.031) if broad else rng.uniform(.0024,.0058)
        width*=(1.,1.114,1.371,1.47,1.791)[lod]
        twist=rng.uniform(-.773,.796)
        fall=rng.uniform(.163,.967)
        tone=V((.186,.331,.102) if broad else (.086,.201,.097))
        tone=tone.lerp(V((.39,.499,.114) if broad else (.27,.37,.114)),rng.random())
        if j%17==9:tone=V((.514,.331,.153))
        def mid(t):
            q=root+u*reach*(t*.273+.727*t*t)+v*(.034*twist*sin(pi*t))
            z=peak*(t*1.769-.656*t*t-.73*fall*t*t*t)-.016
            return q+Z*z
        old=None
        for k in range(step+1):
            t=k/step
            p=mid(t)
            tangent=unit(mid(t+.01)-mid(t-.01))
            side=unit(v-tangent*v.dot(tangent))
            roll=t*t*twist
            side=side*cos(roll)+tangent.cross(side)*sin(roll)
            ridge=tangent.cross(side)
            size=width*(.051+.956*sin(pi*t**1.4) if broad else 1.-.886*t*t)
            row=[]
            for b in range(crease+1):
                x=b/crease*2.-1.
                pleat=.177*abs(x)+.064*cos(pi*2*x)
                color=tone*(.511+.543*t+.193*max(0.,1.-abs(x)*4.))
                pos=p+side*x*size+ridge*size*pleat
                row.append(sh.v(pos,color,(t,b/crease),.44 if broad else .42))
            if old:
                for i in range(crease):sh.face(old[i],row[i],row[i+1],old[i+1])
            old=row
    return sh

def create(name,lod,root,materials):
    sh=apron(lod) if name=='rootwash' else grit(lod) if name=='pebbles' else herb(lod,name=='plantain')
    ob=sh.finish(LABELS[name]+f' · {lod}',root,f'{name}-{lod}',materials)
    if name=='rootwash' and lod==0:
        ob.shape_key_add(name='现状')
        key=ob.shape_key_add(name='压实')
        for p in key.data:
            p.co.z*=.646
        key.value=.089
    return ob

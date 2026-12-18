"""JY-02 · Fronds and shed leaves in local metres. Generate with cultivate.py."""
from atelier import Sheet,V,Z,orient,unit,gold
from random import Random
from math import pi,cos,sin

KEYS=['sword','pinna','lance','cupped']
LABELS={'sword':'疏蕨 · 披针','pinna':'密蕨 · 羽状','lance':'薄褐叶 · 内卷','cupped':'阔斑叶 · 虫蚀'}
EVIDENCE='JY-02. Interpretive understory at the 7-point summit trail. No botanical species or stem locations were surveyed.'

def join(s,old,row,reverse=False):
    if old:
        for i in range(len(row)-1):
            face=(old[i],row[i],row[i+1],old[i+1])
            s.face(*(face[::-1] if reverse else face))
    return row

def fallen(lod,wide):
    """Split centre rib and curled edge. Keep contact at the same point at every cut."""
    s=Sheet(48)
    n=(18,12,6,4,2)[lod]
    w=(8,4,2,2,2)[lod]
    old=None
    for j in range(n+1):
        t=j/n
        u=t-.5
        row=[]
        length=.103 if wide else .139
        span=.034 if wide else .023
        mid=sin(t*pi)**(.78 if wide else 1.19)
        for k in range(w+1):
            x=2*k/w-1.
            lift=.003*abs(x)+.013*x*x*abs(x)*(.5+.27*sin(t*12.81))+.011*u*u
            if wide:
                bite=max(0.,1.-abs(t-.33)*13)*max(x,0.)
                side=1.-.348*bite+.026*cos(40*t)+.089*u
            else:
                lift+=.008*t*t*x*x
                side=1.-.651*u+.063*cos(29*t)
            # The keel crosses zero slightly. The rolled margins break
            # grazing highlights and keep the silhouette visible on slopes.
            p=V((u*length,span*(x*side*(.023+mid)+.146*sin(3.4*t)),lift-.0012))
            fold=.281*sin(16*t-4*x)*cos(t*11.+3*x)
            tint=V((.483,.283,.107) if wide else (.621,.385,.146))
            tint*=.911+.248*t+.186*(x==0)+fold-.184*abs(x)
            row.append(s.v(p,tint,(t,.5+.5*x),.158 if wide else .693))
        old=join(s,old,row)
    return s

def frond(lod,compact):
    s=Sheet(47)
    count=((8,7,6,5,4) if compact else (6,5,5,4,3))[lod]
    for j in range(count):
        rng=Random((52811 if compact else 12103)+277*j)
        u=orient(j*gold+rng.uniform(-.37,.34))
        v=Z.cross(u)
        reach=rng.uniform(.183,.303) if compact else rng.uniform(.229,.371)
        age=(.32,.917,.734,.491,.153,.821,.782,.194)[j]
        height=rng.uniform(.281,.466)*(.849 if compact else 1.)
        lean=rng.uniform(-.119,.173)
        tilt=rng.uniform(-.826,.757)
        span=.048 if compact else .037
        base=rng.uniform(.007,.029)
        ph=rng.uniform(.1,4.)
        green=V((.101,.208,.062) if compact else (.147,.274,.074))
        new=V((.408,.538,.107))
        pigment=green.lerp(new,.672-.562*age)
        if j==5:pigment=V((.371,.304,.089))
        def centre(t):
            return u*(base+reach*(t*(.091+.31*age)+t*t*(.909-.31*age)))+v*(.071*sin(pi*t*.719)*lean*3.3)+Z*(height*t*(1.886-.375*t-(.254+.865*age)*t*t)-.038)
        def frame(t):
            p=centre(t)
            d=unit(centre(t+.006)-centre(t-.006))
            side=unit(v-d.dot(v)*d)
            q=t*tilt+.094*sin(6.5*t+ph)
            side=side*cos(q)+d.cross(side)*sin(q)
            return p,d,side,d.cross(side)
        def pinna(t):
            return max(.021,sin(max(0.,(t-.125)/.875)*pi)**.679*(1.207-.341*t))
        n=(23,16,13,8,4)[lod]
        old=None
        for k in range(n+1):
            t=k/n
            p,d,side,b=frame(t)
            rib=.00245*(1.-.871*t)
            if lod<2:
                w=rib+span*max(0.,(t-.831)*5.8)*pinna(t)
            else:
                lobe=.646 if k%2 else 1.084
                w=rib+span*(.796 if lod==2 else .989)*pinna(t)*lobe
            row=[]
            for x in ((-1,0,1) if lod<3 else (-1,1)):
                color=(pigment*1.112+V((.095,.051,.018)) if x==0 else pigment)*(.441+.615*t)
                row.append(s.v(p+w*(x*side+b*(.107-.216*abs(x))),color,(t,.5+.5*x),.534))
            old=join(s,old,row)
        if lod>=2:continue
        wings=(12 if compact else 10) if lod==0 else (9 if compact else 8)
        subdivisions=5 if lod==0 else 3
        for k in range(wings):
            for hand in (-1,1):
                t=.214+.706*(k+(.34 if hand<0 else 0.))/wings
                p,d,side,b=frame(t)
                # Centre the pinna on the actual polyline, avoiding a
                # hairline gap under the curved tip at either resolution.
                lo=int(t*n)
                p=centre(lo/n).lerp(centre((lo+1)/n),t*n-lo)
                leafsize=span*pinna(t)*(.812+.273*rng.random())
                width=.0115*(1.-.38*t)*(.88+.19*rng.random())*(1. if lod==0 else 1.35)
                sinuous=.21*cos(4.7*k+ph)
                old=None
                for step in range(subdivisions+1):
                    a=step/subdivisions
                    w=width*(.072+.962*sin(pi*a**.804))
                    mid=p+leafsize*(side*(a*hand)+d*(.342*a+.271*a*a)+b*(a*.398-.47*a*a+sinuous*a))
                    row=[]
                    for x in ((-1,0,1) if lod==0 else (-1,1)):
                        p1=mid+(d*x+b*(.21*abs(x)-.148))*w
                        color=pigment*(.576+.46*t+.19*a+.113*(x==0)+.079*cos(k*7+hand))
                        row.append(s.v(p1,color,(a,.5+.5*x),.534))
                    old=join(s,old,row,hand>0)
    return s

def create(name,lod,root,materials):
    canopy=name in ('sword','pinna')
    blade=frond(lod,name=='pinna') if canopy else fallen(lod,name=='cupped')
    ob=blade.finish(LABELS[name]+f' · L{lod}',root,f'{name}-{lod}',materials)
    if lod==0:
        ob.shape_key_add(name='自然弧度')
        key=ob.shape_key_add(name='垂尖' if canopy else '回卷')
        for point in key.data:
            p=point.co
            if canopy:p.z-=.91*(p.x*p.x+p.y*p.y)*min(1.,max(0.,p.z*9))
            elif p.z>0:p.z*=1.53
        key.value=.18
    return ob

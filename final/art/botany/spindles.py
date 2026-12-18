"""Late-autumn lotus petioles. Each clump shares one submerged rhizome."""
from math import cos, sin, pi, tau
from random import Random
from atelier import Sheet, V, Z, orient, unit, smooth, gold
EVIDENCE='杨公堤 · 玉带桥  _K1A1603 / _K1A1595  棱线取自实景，地下根距、断茎微形和瓣数为估计。'
LABELS={'wisp':'露尖 · 裂纤','flax':'斜折 · 空梗','gnarl':'结蒂 · 细褶','reedbed':'低伏 · 贴水'}
KEYS=list(LABELS)
# Individual stems. Root X and Y, rise, sweep X and Y to shoulder, final turn
# in radians, length of collapsed section, angle beyond horizontal.
HABIT=[
 [(.014,-.019,.764,.069,-.005,.374,.033,-.76),
  (-.12,.094,.609,-.061,.099,2.4,.183,.96),
  (.135,.061,.421,.092,.015,-.7,.127,-.197),
  (-.077,-.159,.583,-.154,-.036,-1.22,.111,1.07),
  (.071,-.112,.329,.037,-.076,2.395,.221,1.632),
  (.161,-.106,.187,-.152,.022,-1.,.116,.617)],
 [(.031,.091,.578,-.048,-.066,.177,.248,1.359),
  (-.063,-.002,.808,.044,.043,.91,.037,-.194),
  (.128,-.096,.681,.164,.026,1.705,.122,.492),
  (-.11,-.139,.47,-.212,.118,3.3,.121,.694),
  (.054,-.084,.307,-.042,-.079,-2.3,.201,.894),
  (-.009,.213,.266,-.032,.173,.347,.132,1.49)],
 [(.047,.006,.695,-.096,.078,-1.719,.027,-.67),
  (-.117,.133,.758,.075,.161,1.12,.049,-.828),
  (-.072,-.104,.41,.098,.097,.165,.283,1.047),
  (.177,.082,.544,.07,.061,2.451,.062,-.825),
  (.038,-.119,.276,.177,-.097,-.497,.101,.48),
  (-.11,.018,.371,-.067,-.109,-1.28,.249,1.338)],
 [(.027,.05,.626,.073,-.055,.123,.102,1.355),
  (-.058,.061,.478,-.107,.108,1.237,.194,.538),
  (-.027,-.018,.503,.09,.181,.62,.093,-.761),
  (-.159,-.135,.211,-.018,-.175,.145,.211,.787),
  (.186,-.126,.304,.057,-.18,-1.22,.186,.682),
  (-.142,.113,.124,-.154,.074,2.517,.087,.841)]
]

def torn(mesh,end,side,lod,age):
    # A few clinging shards. Buckle the midrib, leave slits between fingers.
    front=Z.cross(side)
    for count in range((5,4,3,2,1)[lod]):
        theta=(0,.42,-.74,1.221,-1.571)[count]
        v=side*cos(theta)+front*sin(theta)
        n=Z.cross(v)
        long=(.136,.086,.109,.064,.079)[count]
        w=(.0182,.011,.013,.0068,.0051)[count]
        old=None
        cuts=(7,4,3,2,1)[lod]
        bands=(4,3,2,1,1)[lod]
        for k in range(cuts+1):
            t=k/cuts
            center=end+v*(.061*(sin(1.89*t)+.047*cos(5*t)*t))+Z*(.052*t*(1.-t)-long*t*t)
            row=[]
            for b in range(bands+1):
                p=b/bands*2.-1.
                pos=center+n*(w*p*(.166+.929*sin(t*2.647)))+v*(.011*p*p*t)
                pos+=Z*(.004*sin(3*p+tau*t)*t+.013*t**3*sin(4*p+3.76*count))
                color=V((.824,.518,.22))*(.83+.13*p+.067*sin(theta*7+t*15))
                row.append(mesh.v(pos,color*age,(t,.467+.243*p+.042*count),.91))
            if old:
                for i in range(bands):mesh.face(old[i],old[i+1],row[i+1],row[i])
            old=row

def create(name,lod,root,materials):
    stalk=Sheet(46)
    paper=Sheet(46)
    index=KEYS.index(name)
    # Preserve the tallest three broken ends on every cut. The reduction in
    # coverage from L2 onward is offset by a fractional-pixel width allowance.
    for k,(x,y,h,dx,dy,turn,length,elbow) in enumerate(HABIT[index][:(6,6,6,6,4)[lod]]):
        rand=Random(9467+index*1647+k*571)
        piv=V((x,y,0))
        sweep=V((dx,dy,0))
        side=orient(turn)
        flip=Z.cross(side)
        roll=rand.uniform(.012,.034)*flip
        def at(t):
            return piv+Z*(h*t)+sweep*(t*(.439+.561*t))+roll*(sin(t*pi*1.412)-t*sin(pi*1.412))
        joint=piv+Z*h+sweep
        start=piv-Z*.106-sweep*.107
        # Hold the material coordinate near the waterline as the stem falls.
        point=joint+length*(side*cos(elbow)-Z*sin(elbow))
        brow=joint+(point-joint)*.31+Z*(.093*length)
        ladder=(13,7,4,2,1)[lod]
        arc=[start]+[at(i/ladder) for i in range(1,ladder)]+[joint]
        age=rand.uniform(.707,1.102)
        radius=rand.uniform(.00311,.00546)*(1.,1.,1.107,1.561,2.566)[lod]
        def color(t,p):
            unlit=V((.257,.132,.07))
            sun=V((.981,.574,.303))
            w=.073+.927*smooth(-.079,h*.887,p.z)
            return unlit.lerp(sun,w)*age*(.921+.081*sin(p.z*28+3.142*k))
        thick=[radius*(1.-.389*(t/ladder)**1.61) for t in range(ladder+1)]
        # Tip preserved near the viewer, at distance keep the profile where
        # screen coverage warrants it. Winding follows the local stalk tangent.
        if length>(0.,0.,.017,.073,.161)[lod]:
            if length>.078 and lod<3:
                arc.append(brow)
                thick.append(radius*.696)
            arc.append(point)
            thick.append(radius*.497)
        stalk.strand(arc,thick,(8,4,1,1,1)[lod],color,grain=.273,part=.38,steps=1,tip=lod==0)
        tip=arc[-1]
        if lod<=1:
            axis=unit(tip-arc[-2])
            for i in range((5,2)[lod]):
                radial=orient(i*gold+turn)
                radial=unit(radial-axis*axis.dot(radial),flip)
                fibre=radial*.0032+axis*.012
                stalk.strand([tip+.002*radial,tip+fibre,tip+fibre*(1.41+.39*sin(i))+axis*.006],
                             [.00081,.00061,.00048],1,V((.868,.594,.296))*age,part=.38)
        if index==2 and k==0:
            torn(paper,tip,side,lod,age)
    key=f'{name}-{lod}'
    stem=stalk.finish('裂梗 · '+key,root,key,materials)
    paper.finish('挂叶 · '+key,root,key,materials)
    if not lod and index!=2:
        stem.shape_key_add(name='基础形')
        spring=stem.shape_key_add(name='离散前倾')
        for j,p in enumerate(stalk.p):
            q=V(p)
            x=.036*smooth(.012,.776,q.z)
            spring.data[j].co+=V((x,-.33*x,.072*x))
        spring.slider_min=-1.
        # Specimens with a hanging blade keep a fixed attachment. The GL
        # shader bends the entire cluster with a continuous deformation.
    return stem

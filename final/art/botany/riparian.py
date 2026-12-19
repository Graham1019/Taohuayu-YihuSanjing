"""Curated, editable shoreline sections for the two Quyuan approaches.

The waterline and native substrate are fitted in GardenEdge.inl. Here the
objects stay in metres at their original survey pivots. Stone faces carry
the world slot 241 and a metric unwrap for the silt and capillary layer.
"""
from math import pi,sin,cos,tau,copysign,exp
from random import Random
from atelier import Sheet,orient,unit,smooth,ip,V,X,Y,Z,gold

# Half extents, outward taper exponent, crown slip and bed colour. Profiles
# start below the water. Abrupt changes leave a shelf at the shallow ledge.
BEDS={
  'schist':((.573,.353,.298),.657,.21,(.422,.439,.409),.453,
            (.0,.534,.735,.86,.933,.867,.806,.915,.983,.963,.891,.716,.657,.627,.377,.0)),
  'tilt':  ((.791,.568,.583),.714,-.284,(.449,.421,.361),2.73,
            (.0,.536,.731,.924,.929,.869,.873,1.,.941,.736,.843,.857,.764,.619,.578,.0)),
  'toe':   ((.376,.331,.209),.781,-.18,(.469,.422,.369),4.64,
            (.0,.558,.793,.871,.92,.97,.971,1.,.953,.914,.854,.762,.611,.474,.283,.0)),
  'crag':  ((.824,.537,.533),.61,.29,(.408,.396,.346),1.57,
            (.0,.664,.879,.931,.871,.934,.994,.873,.959,.97,.822,.789,.637,.641,.426,.0))
}
LABELS={'schist':'低矶 · 薄层剥落','tilt':'坡石 · 斜裂','toe':'水脚 · 卵砾','crag':'坡石 · 双肩',
        'sedge':'汀草 · 细茎','rush':'汀草 · 宿穗','tuft':'水沿 · 麦冬'}
KEYS=tuple(LABELS)
def curve(v,b):
    return copysign(abs(v)**b,v)

def geology(name,lod,root,materials):
    dims,form,slip,base,phase,profile=BEDS[name]
    sheet=Sheet(15)
    count=(34,21,13,9,6)[lod]
    layers=(18,12,7,4,3)[lod]
    pigment=V(base)
    amplitude=.483 if name=='toe' else 1.
    # The front lip breaks under its own weight. The exposed surface
    # tilts in two axes, with one worn cleft and a separate line of moss.
    def sample(a,t):
        y=2*t-1
        rim=ip(profile,t)
        grain=.114*cos(3*a+phase)+.079*cos(5*a+.294+phase)+.032*sin(7*a-2.857*t)
        lip=.886*sin(a*3+phase-.619)+.119*cos(a*2+.94)
        weather=.031*sin(9*a+phase+18.27*t)+.021*sin(13*a-16.911*t)+.017*cos(23.81*t+4*a)
        cleft=exp(-18.*(cos(a+.37*phase)+.227*y-.133)**2)
        breakage=.09+.072*cos(t*11.89+2.73)
        if name=='crag':
            breakage+=.182*smooth(.46,.87,t)
        size=rim*(1.+amplitude*(grain+weather-cleft*breakage))
        x=size*curve(cos(a),form)+y*slip
        depth=size*curve(sin(a),form)+.067*y*y-.092*y
        h=y+.086*x+.118*depth
        h+=amplitude*rim*(.071*lip+.018*cos(6*a+phase+3*t)+.027*sin(5*a-.574))
        h-=rim*cleft*.055*amplitude
        p=V((x*dims[0],depth*dims[1],h*dims[2]))
        value=.763+.218*t+.03*cos(5*a+2.67*t)+.052*sin(6.891*t+2.93*x)
        oxide=V((.466,.324,.211))
        dye=pigment.lerp(oxide,.26*smooth(.3,.8,lip))
        dye*=value*(1.-.279*amplitude*cleft)
        moss=smooth(.449,.821,lip+.331*sin(10.*x+3.*depth)+.051*cleft)*smooth(.27,.68,t)
        dye=dye.lerp(V((.258,.311,.164)),moss*.582)
        return p,dye
    previous=None
    for k in range(layers+1):
        t=k/layers
        end=k in (0,layers)
        row=[]
        for j in range(1 if end else count):
            a=tau*(j/count+.016*sin(phase+t*4.1))
            p,dye=sample(a,t)
            row.append(sheet.v(p,dye,part=241.))
        if previous:
            for j in range(count):
                n=(j+1)%count
                if k==1:
                    sheet.face(previous[0],row[n],row[j])
                elif k==layers:
                    sheet.face(previous[j],previous[n],row[0])
                else:
                    a,b,c,d=previous[j],previous[n],row[n],row[j]
                    # Take the less distorted diagonal across each ledge.
                    if (V(sheet.p[a])-V(sheet.p[c])).length<(V(sheet.p[b])-V(sheet.p[d])).length:
                        sheet.face(a,b,c)
                        sheet.face(a,c,d)
                    else:
                        sheet.face(a,b,d)
                        sheet.face(d,b,c)
        previous=row
    key=f'{name}-{lod}'
    ob=sheet.finish(LABELS[name]+f' · {lod}',root,key,materials)
    me=ob.data
    # Project along the dominant normal, preserving metres. Slabs have
    # continuous UVs within each patch. Switch planes at steep breaks.
    uv=me.uv_layers.active
    for face in me.polygons:
        axis=max(range(3),key=lambda k:abs(face.normal[k]))
        i,j=[(1,2),(2,0),(0,1)][axis]
        scale=1. if face.normal[axis]>0. else -1.
        for k in face.loop_indices:
            p=me.vertices[me.loops[k].vertex_index].co
            uv.data[k].uv=(p[i]*scale+.389*phase,p[j]+.217*phase)
    if name=='schist' and lod==0:
        # Carry the three loops of the top chart around the exposed shoulder.
        from landing.ledge import joint
        joint(me)
    me.set_sharp_from_angle(angle=.826 if name!='toe' else 1.18)
    me.update()
    if lod==0:
        ob.shape_key_add(name='岩层')
        shelf=ob.shape_key_add(name='临水坡面')
        shear=ob.shape_key_add(name='顶面错层')
        for i,p in enumerate(sheet.p):
            x,y,z=(p[k]/dims[k] for k in range(3))
            band=smooth(-.97,-.51,y)*(1.-smooth(-.44,.031,y))
            shelf.data[i].co.y+=.064*band*smooth(-.36,.67,z)
            shelf.data[i].co.z-=.027*band*smooth(-.48,.19,z)
            shear.data[i].co.x+=smooth(.29,.73,z)*.061
        shelf.value=.293
        shear.value=.223
        shelf.slider_min=shear.slider_min=-1.
    return ob

def foliage(name,lod,root,materials):
    tall=name=='rush'
    narrow=name=='tuft'
    mesh=Sheet(47)
    strands=(47,27,14,9,6)[lod] if tall else (66,32,19,11,7)[lod]
    steps=(8,5,3,2,1)[lod] if not narrow else (6,4,3,2,1)[lod]
    folds=2 if lod==0 else 1
    for j in range(strands):
        rng=Random((15191 if tall else 49631 if narrow else 24371)+487*j)
        seed=gold*j
        turn=seed+rng.uniform(-.47,.39)
        arm=orient(turn)
        flat=orient(seed+pi*.5)
        base=orient(seed)*rng.uniform(.015,.16 if tall else .211)
        color=V((.251,.323,.126)).lerp(V((.489,.576,.181)),rng.uniform(.117,.849))
        if narrow:
            color=V((.111,.261,.135)).lerp(V((.241,.366,.173)),rng.random())
        if j%9==3:
            color=V((.557,.481,.247))
        width=rng.uniform(.006,.012)*(.659 if narrow else 1.)
        width*= (1.,1.17,1.49,1.93,2.6)[lod]
        height=rng.uniform(.393,.771) if tall else rng.uniform(.174,.319) if narrow else rng.uniform(.261,.549)
        span=rng.uniform(.089,.537 if tall else .279 if narrow else .319)
        fall=rng.uniform(.017,.38 if tall else .293 if narrow else .47)*height
        twist=rng.uniform(-.587,.784)
        wave=rng.uniform(-.13,.163)
        if j%5==0:
            fall*=1.81
        def axis(t):
            p=base+arm*span*(.26*t+.74*t*t)
            p+=flat*span*wave*sin(t*pi)
            return p+Z*(-.061+height*(1.422*t-.422*t*t)-fall*t*t*t)
        old=None
        for i in range(steps+1):
            t=i/steps
            v=axis(t)
            w=width*(.163+.916*(1.-t**2.41))
            step=1./steps
            tangent=unit(axis(min(1.,t+step))-axis(max(0.,t-step)))
            # Preserve the same edge order even when the leaf folds back
            # on itself at the tip. Direct tangent.cross(arm) can reverse.
            wing=Z.cross(arm)
            wing=unit(wing-wing.dot(tangent)*tangent,flat)
            up=wing.cross(tangent)
            swing=twist*t+wave
            wing=wing*cos(swing)+up*sin(swing)
            up=wing.cross(tangent)
            if t==1 and steps>1:
                w*=.274
            row=[]
            for k in range(folds+1):
                frac=k/folds
                s=2*frac-1
                p=v+wing*w*s+up*(.283*abs(s)*w)
                dye=color*(.428+.622*smooth(0.,.82,t))*(.992-.157*abs(s))
                dye=dye.lerp(V((.551,.426,.237)),smooth(.836,1.,t)*(.19+.44*abs(wave)))
                row.append(mesh.v(p,dye,(t,frac),.438,up-.29*s*wing))
            if old is not None:
                for k in range(folds):
                    mesh.face(old[k],old[k+1],row[k+1],row[k])
            old=row
    if tall:
        for j in range((5,4,3,2,1)[lod]):
            rng=Random(37493+233*j)
            reach=orient(j*gold+.42)
            tip=Z*rng.uniform(.627,.998)+reach*rng.uniform(.167,.362)
            base=reach*.041-Z*.082
            points=[base,tip*.472-.061*reach,tip] if lod<=2 else [base,tip]
            brown=V((.596,.497,.294))
            mesh.strand(points,[.0048,.0032,.0019] if lod<=2 else [.005,.003],(5,3,2,1,1)[lod],brown*.67)
            length=unit(tip)
            delta=.138*length
            mesh.strand([tip-.007*length,tip+.217*delta,tip+.731*delta,tip+delta],
                        [.0042,.012,.009,.0014],(6,4,2,1,1)[lod],brown,tip=lod<=1)
            if lod<2:
                for k in range(23 if lod==0 else 9):
                    t=k/23 if lod==0 else k/9
                    sprig=orient(k*gold)
                    p=tip+t*delta
                    mesh.strand([p,p+.026*sprig*(1-.63*t)+.014*length],
                                [.0037,.00079],1,brown*(.878+.223*rng.random()))
    key=f'{name}-{lod}'
    return mesh.finish(LABELS[name]+f' · {lod}',root,key,materials)

def create(name,lod,root,materials):
    if name in BEDS:
        return geology(name,lod,root,materials)
    return foliage(name,lod,root,materials)

"""Fit the ground-floor east posts, a pair of shutter bays and rail returns.

The upper assembly, lateral galleries, lamp mounts and sign origin stay in
place. The four post axes are shared by the saved mesh and walk cylinders.
"""
from array import array
from math import cos,sin,pi,tau,exp
import bpy
from random import Random
from fitting import (X,Y,Z,V,Bay,WOOD,STONE,LACQUER,BRONZE,new_finish,cut,
                     pieces,profile,shifted,bead,tint_range,dist,band_uv)


POST = new_finish(501,"褐色透明罩面",0x9F7960,WOOD,.39)
BEAM = new_finish(502,"榆木承托",0x966041,WOOD,.48)
STRIP = new_finish(503,"细木起线",0xBA8052,WOOD,.44)
LATTICE = new_finish(503,"格心",0x976142,WOOD,.51)
STILE = new_finish(503,"隔扇边梃",0xA36243,WOOD,.45)
FIELD = new_finish(503,"裙板",0x774F39,WOOD,.51)
RING = new_finish(504,"榫头断面",0x8F6549,WOOD,.57)
SHOE = new_finish(505,"护脚罩漆",0x49332A,LACQUER,.46)
RED = new_finish(505,"深绛漆",0x923C29,LACQUER,.37)
GRANITE = new_finish(509,"础石",0xBDB9AE,STONE,.76)
BED = new_finish(509,"础板",0xA8A59A,STONE,.82)
HAND = new_finish(514,"磨光扶手",0x946242,WOOD,.38)
LOCK = new_finish(515,"胎铜",0x9B713D,BRONZE,.49)
DARK = new_finish(515,"铜座",0x76583A,BRONZE,.6)
PLATE = new_finish(516,"执手底板",0x775238,BRONZE,.57)
RUBBED = new_finish(517,"执手环",0xC3975A,BRONZE,.34)

CENTER = 3.307*.399
BAY = .5*(3.307+CENTER)
LEAF = .5*(3.307-CENTER-1.09*.129)


def shaft(work,i,y):
    """A shaft and packing ring on a sheltered square-and-round foot."""
    c=V((2.994,y,0))
    bearing=work.add("柱下 · 方础与覆盆","M")
    collar=work.add("柱下 · 木护脚","D")
    foot=work.add("柱下 · 垫片收口","F")
    element=work.add(f"廊柱 · {i+1}","S")
    head=work.add("柱头 · 榫肩","D")
    # The upper part of the square transition is chamfered in both section
    # directions to catch a thin light rather than a perfect box corner.
    rings=[]
    bearing_edge=[]
    for z,w,r in ((-.004,.329,.011),(.006,.341,.012),(.012,.344,.013),(.032,.344,.013),
                  (.064,.344,.013),(.071,.342,.012),(.077,.335,.011),(.081,.325,.01)):
        ring=[]
        for side in range(4):
            a=.5*pi*side
            corner=(.5*w-r)*(X*(cos(a)-sin(a))+Y*(cos(a)+sin(a)))
            for j in range(4):
                u=a+j*pi/6.
                ring.append(c+corner+X*(r*cos(u))+Y*(r*sin(u))+Z*z)
        rings.append(ring)
        bearing_edge.append(V((.5*w,z)))
    start=len(bearing.vertices)
    bearing.sweep(rings,BED,soft=True,tex=(.71*i,y),lengths=list(dist(bearing_edge)))
    band_uv(bearing,start,16,y)
    tint_range(bearing,start,lambda p:.84+.15*min(1.,(p.z+.01)/.083))
    start=len(bearing.vertices)
    # The narrow foot of a single worked stone returns into a low fillet.
    # A fuller shoulder eases into the bearing surface under the post.
    cap=((.079,.150),(.081,.155),(.085,.1583),(.089,.159),(.092,.159),
         (.095,.157),(.097,.152),(.099,.149),(.103,.148),(.106,.149),
         (.109,.152),(.113,.157),(.119,.160),(.127,.1605),(.135,.1594),
         (.142,.1567),(.149,.152),(.157,.145),(.162,.141),(.165,.1395),
         (.168,.139),(.17,.137))
    bearing.spindle(c,cap,GRANITE,count=44,tex=(.39*i,1.6*y),angle=pi)
    for j in range(len(cap)):
        for k in range(44):
            angle=pi+tau*k/44.
            v=bearing.vertices[start+j*44+k]
            # Leave the top plane flat and the seat concentric. Local tool
            # marks break the perfectly turned silhouette lower down.
            depth=min(1.,max(0.,(.166-v.z)/.018))
            relief=.00046*sin(7*angle+2.73*i)+.00032*cos(13*angle+v.z*84.)
            v+=(X*cos(angle)+Y*sin(angle))*depth*relief
            v.z+=depth*.00043*sin(9*angle+1.3*i)
    band_uv(bearing,start,44,1.6*y)
    def discolour(p):
        # A little wash and sediment on the foot, diminishing with height.
        m = .6+.21*cos(31.*p.y+1.1*i)+.19*sin(51.*p.x+4.7*i)
        level = .123*m*exp(-((p.z-.105)/.044)**2)
        level+=.051*exp(-((p.z-.166)/.011)**2)
        return 1.-level,1.-.93*level,1.-1.26*level
    tint_range(bearing,start,discolour)
    start=len(collar.vertices)
    collar.spindle(c,((.168,.1295),(.171,.1315),(.174,.133),(.181,.133),(.185,.1325),
                      (.188,.1314),(.19,.1292),(.1904,.128)),SHOE,count=44,
                    angle=pi,tex=(.41*i,2.3*y),caps=0)
    band_uv(collar,start,44,2.3*y)
    start=len(foot.vertices)
    foot.spindle(c,((.169,.133),(.17,.1359),(.1712,.1367),(.1727,.1361),(.1735,.132)),
                 BEAM,count=44,angle=pi,caps=0)
    band_uv(foot,start,44,.36*i)
    # Keep the longitudinal seam on the room side. Use a cylindrical reference
    # length for V so a slight swelling never creates a UV seam along a ring.
    n=40
    guide=((.169,.128),(.193,.129),(.211,.1294),(.263,.131),(.348,.1316),(.561,.1312),
           (.824,.1309),(1.146,.1306),(1.387,.13),(1.963,.1297),(2.385,.129),
           (2.96,.1279),(3.116,.1273),(3.23,.127),(3.531,.1255))
    rings=[]
    for z,r in guide:
        ring=[]
        for j in range(n):
            angle=tau*j/n+pi
            radius=r+.00033*cos(3.*angle+1.72*i)+.00018*sin(5.*angle+z)
            ring.append(c+V((radius*cos(angle),radius*sin(angle),z)))
        rings.append(ring)
    ids=[]
    rng=Random(2731+i*173)
    start_v=rng.uniform(0.,2.)
    for j,row in enumerate(rings):
        ids.append(element.ring(row))
        if not j:continue
        a,b=guide[j-1][0]-.169,guide[j][0]-.169
        for q in range(n):
            r=(q+1)%n
            t=start_v+q*tau*.129/n
            u=start_v+(q+1)*tau*.129/n
            element.face((ids[j-1][q],ids[j-1][r],ids[j][r],ids[j][q]),
                         ((a,t),(a,u),(b,u),(b,t)),POST,soft=True)
    for j,edge in ((0,ids[0][::-1]),(-1,ids[-1])):
        element.face(edge,[(element.vertices[t].x-c.x,element.vertices[t].y-y) for t in edge],RING)
    def hand(p):
        v=(p-c)/.13
        reach=max(0.,.64*v.x-.72*v.y*(1. if y>0 else -1.)) if abs(y)<2. else 0.
        rub=exp(-((p.z-1.105)/.284)**2)*reach**4
        heel=exp(-((p.z-.197)/.085)**2)
        hue=.991+.018*sin(i*2.7)-.12*heel-.043*rub
        return hue+.021*rub,hue,hue-.014*rub
    tint_range(element,0,hand)
    # Taper into the underside of the existing beam without lowering the
    # doorway, moving the sign or lengthening the eaves.
    start=len(head.vertices)
    head.spindle(c,((3.143,.125),(3.148,.13),(3.16,.131),(3.17,.137),
                    (3.182,.142),(3.213,.146),(3.222,.15),(3.23,.157),(3.256,.157)),
                 BEAM,count=32,caps=0,angle=pi,tex=(.388*i,y*.72))
    band_uv(head,start,32,y*.72)
    start=len(head.vertices)
    head.spindle(c,((3.148,.13),(3.149,.133),(3.158,.134),(3.164,.131)),
                 SHOE,count=32,caps=0,angle=pi)
    band_uv(head,start,32,.37*i)


def replace_posts(work):
    for name,count in (('东',3),('北',1)):
        for key,members in (("S",1),("M",2),("D",2)):
            obj=bpy.data.objects[f"下层 · {name}柱枋 · {key}"]
            def column(p):
                return abs(p.c.x-2.994)<.001 and any(abs(abs(p.c.y)-t)<.001 for t in (CENTER,3.307))
            cut(obj,column,count*members)
    for i,y in enumerate((-3.307,-CENTER,CENTER,3.307)):
        shaft(work,i,y)


def bar(work,p,k,leaf):
    """The previous mullions and short keys are the datum for each eased arris."""
    vertical=p.size.z>p.size.y
    bar=work.add(f"格芯 · {leaf}扇",k)
    rng=shifted(p,"lattice")
    face=STRIP if p.size.z<.19 and vertical else LATTICE
    start=len(bar.vertices)
    # Seat the ends of the short keys and rails a few mm into the adjoining
    # notch. The long mullions stand 5 mm proud of the thinner cross bars.
    size=p.size.copy()
    # The cut ends disappear inside the frame. Keep light samples on the
    # exposed spans as well, or the lattice reads as the same dark plane
    # as the next set of shutters on the opposite side of the hall.
    axis=2 if vertical else 1
    u,v,w=(Z,X,Y) if vertical else (Y,Z,X)
    length=size[axis]+.0018
    if vertical and length<.19:
        # The interrupted keys end in the groove of the horizontal bar.
        # Keep the return below the rail face even at a grazing angle.
        size.x=.0283
    section=profile(size[(axis+1)%3],size[(axis+2)%3],.00185)
    stations=(-.5,0.,.5)
    if length>.5:
        margin=.5-.053/length
        stations=(-.5,-margin,.0,margin,.5)
    rows=[[p.c+u*(s*length)+v*x+w*y for x,y in section] for s in stations]
    bar.sweep(rows,face,tex=(rng.random()*2.3,rng.random()*2.6),caps=0)
    pigment=rng.uniform(.938,1.025)
    tint_range(bar,start,lambda v:pigment)


def offset_uv(stock,first,rng):
    u,v=rng.uniform(-.8,1.2),rng.uniform(-1.1,.73)
    for j in range(first,len(stock.uv),2):
        stock.uv[j]+=u
        stock.uv[j+1]+=v


def oval(stock,center,right,up,width,height,gauge,count,mat,sides=10):
    """Closed elliptical wire, with the circumference shared across the seam."""
    rings=[]
    for i in range(count):
        a=tau*i/count
        point=center+right*(width*sin(a))+up*(height*cos(a))
        tangent=(right*(width*cos(a))-up*(height*sin(a))).normalized()
        radial=(right*(height*sin(a))+up*(width*cos(a))).normalized()
        axis=tangent.cross(radial)
        row=[point+gauge*(radial*cos(tau*j/sides)+axis*sin(tau*j/sides)) for j in range(sides)]
        rings.append((point,stock.ring(row)))
    u=0.
    for (a,left),(b,right) in zip(rings,rings[1:]+rings[:1]):
        d=(b-a).length
        for j in range(sides):
            k=(j+1)%sides
            v0=tau*gauge*j/sides
            v1=tau*gauge*(j+1)/sides
            stock.face((left[j],left[k],right[k],right[j]),
                       ((u,v0),(u,v1),(u+d,v1),(u+d,v0)),mat,soft=True)
        u+=d


def furniture(work,x,y):
    """A fixed pierced eye and a drop pull on each meeting stile."""
    frame=work.add("格扇 · 执手底板","D")
    pull=work.add("格扇 · 穿环","D")
    fitting=work.add("格扇 · 附件","F")
    row=Bay(V((x,y,1.216)),Y)
    rng=Random(3247 if y>0 else 1013)
    for k in (-1.,1.):
        first=[(s,len(s.uv)) for s in (frame,pull,fitting)]
        p=row.move(.0282*k,.0465)
        # The pressed strap sits flush against a flat section of the stile.
        # The last two sections turn the arris into a small highlight.
        arc=[j*pi/16. for j in range(9)]
        outline=[(.0185*sin(t),-.048-.025*cos(t)) for t in arc]
        outline+=[(.0185*cos(t),.044+.023*sin(t)) for t in arc]
        outline.extend([(-a,z) for a,z in outline[-2:0:-1]])
        frame.sweep([[p(a*s,d,z*t) for a,z in outline] for d,s,t in
                     ((-.0015,.96,.99),(.0002,1.,1.),(.0037,1.,1.),(.0046,.976,.992),(.0049,.932,.983))],
                    PLATE,soft=True,caps=3)
        for z in (-.05,.051):
            fitting.spindle(p(0,.0045,z),((0.,.0044),(.0012,.0048),(.0023,.0038),(.003,.0017)),
                            LOCK,axis=X,count=12,caps=2)
        # The return of the eye enters the plate by 1 mm. The two wires
        # link at right angles. The lower arc hangs just clear of the plate.
        pivot=p(0,.0155,.022)
        oval(pull,pivot,X,Z,.0089,.0089,.0027,20,LOCK)
        upright=V((.107,0.,1.)).normalized()
        crown=pivot-Z*(.0089-.0027-.0035)
        oval(pull,crown-upright*.028,Y,upright,.0168,.028,.0035,36,RUBBED,sides=12)
        for stock,start in first:
            offset_uv(stock,start,rng)
    for k in (-1.,1.):
        center=y+k*(LEAF-.034)
        for height in (.681,2.989):
            # Dull hinge plates at the hinge side only.
            first=len(fitting.uv)
            v=V((x+.048,center,height))
            fitting.block(v,(.006,.048,.094),LOCK,edge=.003,axis=2)
            fitting.pipe(v+V((.004,k*.019,-.048)),v+V((.004,k*.019,.048)),.0068,DARK,count=8)
            for h in (-.031,.031):
                t=v+V((.002,-k*.006,h))
                fitting.pipe(t,t+X*.0032,.0042,LOCK,count=8,caps=2)
            offset_uv(fitting,first,rng)


def fillet(stock,u,lower,upper,tex):
    """Taper a half-round raised bead into the shoulder at both stops."""
    shape=[(-.002,-.0038),(.0003,-.0038),(.0024,-.0031),(.0035,-.0017),(.0039,0.),
           (.0035,.0017),(.0024,.0031),(.0003,.0038),(-.002,.0038)]
    stations=((lower,.38),(lower+.003,.93),(lower+.008,1.),
              (upper-.008,1.),(upper-.003,.93),(upper,.38))
    stock.sweep([[V((2.9045+x*s,u+y*s,z)) for x,y in shape] for z,s in stations],
                STILE,soft=True,caps=3,cap_paint=RING,tex=tex)


def lower_panel(work,source,label):
    """A shallow field in the floating panel, let into the existing rails."""
    panel=work.add(f"格扇 · {label}裙板","M")
    start=len(panel.vertices)
    rng=shifted(source,"field")
    # Keep the old perimeter inside the groove of the stiles. A short
    # shoulder turns through a broad diagonal onto the central field.
    sections=((-.011,0.),(.002,0.),(.005,.004),(.005,.011),(.006,.013),
              (.012,.024),(.013,.027),(.013,.041),(.013,.081))
    half=source.size*.5
    rings=[]
    for x,inset in sections:
        rings.append(panel.ring([source.c+V((x,u*(half.y-inset),v*(half.z-inset)))
                                 for u,v in ((-1,-1),(1,-1),(1,1),(-1,1))]))
    origin=V((rng.uniform(-1.,1.),rng.uniform(-2.,2.)))
    def face(ids,u,v):
        coords=[]
        for k in ids:
            q=panel.vertices[k]-source.c
            coords.append(origin+V((q.dot(u),q.dot(v))))
        panel.face(ids,coords,FIELD)
    face(rings[0][::-1],Y,Z)
    for i,(outer,inner) in enumerate(zip(rings,rings[1:])):
        for j in range(4):
            k=(j+1)%4
            ids=(outer[j],outer[k],inner[k],inner[j])
            if not i:
                face(ids,Y if j%2==0 else X,X if j%2==0 else Z)
            else:
                face(ids,Y,Z)
    face(rings[-1],Y,Z)
    tint_range(panel,start,lambda p:.977+.023*min(1.,(p.z-.09)/.136))


def panels(work,k,seed):
    label='左' if k<0 else '右'
    for layer,expected in (("D",88),("M",16)):
        obj=bpy.data.objects[f"下层 · 东{label}扇 · {layer}"]
        def was_grid(p):
            return (.691<p.c.z<2.99 and abs(p.c.x-2.859)<.006 and len(p.points)==8)
        changes=[p for p in pieces(obj) if was_grid(p)]
        for s in changes:
            bar(work,s,layer,label)
        cut(obj,was_grid,expected)
        if layer=='M':
            def was_field(p):
                return abs(p.c.x-2.881)<.0001 and abs(p.c.z-.350)<.001 and p.size.z>.49
            for panel in [p for p in pieces(obj) if was_field(p)]:
                lower_panel(work,panel,label)
            cut(obj,was_field,2)
    glass=work.add(f"格扇 · {label}起线","D")
    fine=work.add(f"格扇 · {label}收口","F")
    rng=Random(seed)
    for wing in (-1.,1.):
        # Thin applied beads sit on the original stile shoulders.
        y=BAY*k+LEAF*.5*wing
        bead(glass,(2.895,y,1.844),LEAF-.098,2.301,.019,.022,STILE,edge=.004)
        bead(fine,(2.893,y,1.844),LEAF-.131,2.267,.008,.02,STRIP,edge=.002)
        bead(fine,(2.896,y,3.119),LEAF-.152,.118,.012,.013,STILE,edge=.0025)
        for s in (-1.,1.):
            u=y+s*(LEAF*.5-.0365)
            tex=(rng.random(),rng.random()*2.)
            if s==wing:
                fillet(fine,u,.738,2.935,tex)
            else:
                fillet(fine,u,.738,1.137,tex)
                fillet(fine,u,1.289,2.935,(tex[0]+.551,tex[1]))
                for height in (.669,3.008):
                    # Flush end of a rounded wooden peg through the stile.
                    start=len(fine.uv)
                    fine.spindle(V((2.903,u,height)),((0.,.0067),(.0024,.0067),
                                  (.0031,.0063),(.0034,.0056)),LATTICE,axis=X,
                                 count=14,caps=2,endgrain=RING)
                    offset_uv(fine,start,rng)
        for h in (.621,.696,3.049,3.188):
            fine.block((2.901,y-.006*wing,h),(.016,LEAF-.116,.012),STRIP,edge=.003,
                       tex=(rng.random(),rng.random()*2.))
    furniture(work,2.859,BAY*k)


def grip_profile(r):
    """Section shared by the walk rail and the one facing the pond."""
    return [(-r+.012,-.032),(-r+.004,-.024),(-r,-.008),(-r+.002,.015),(-r+.009,.026),
            (-r+.027,.033),(-.012,.035),(.033,.034),(r-.019,.031),(r-.008,.025),
            (r-.001,.013),(r,-.004),(r-.006,-.021),(r-.014,-.03),(r-.023,-.031)]


def rails(work):
    for label in ("左","右"):
        old=bpy.data.objects[f"东 · 折栏{label} · M"]
        def top(p):
            return p.c.z>.57 and p.size.y>1.
        source=next(p for p in pieces(old) if top(p))
        grip=work.add("折栏 · 磨光搭手","M")
        small=work.add("折栏 · 榫头","F")
        r=source.size.x*.5
        p=source.c
        rng=shifted(source,"rail")
        width=source.size.y
        # The rounded high point is centred slightly inboard.
        path=grip_profile(r)
        def ring(y,scale):
            return [p+X*(x*scale)+Y*y+Z*(z*scale) for x,z in path]
        extent=width*.5
        start=len(grip.vertices)
        grip.sweep([ring(y,s) for y,s in ((-extent,.93),(-extent+.005,1.),(-extent+.143,1.),
                   (-.478,1.),(.422,1.),(extent-.116,1.),(extent-.005,1.),(extent,.93))],
                   HAND,soft=True,cap_paint=RING,tex=(rng.random(),rng.random()))
        def wear(pos):
            alpha=exp(-((abs(pos.y)-1.51)/.214)**2)*max(.0,(pos.z-.567)/.051)
            return (1.+.017*alpha,1.-.026*alpha,1.-.05*alpha)
        tint_range(grip,start,wear)
        cut(old,top,1)
        sign=-1. if label=="左" else 1.
        center=p-Y*(extent*sign)
        for u in (-.032,.032):
            t=center+X*u
            small.pipe(t+Y*(sign*.003),t-Y*(sign*.002),.0077,BEAM,count=10,caps=2)
        # A short under-rail reveal breaks the hard mitre at the stair return.
        small.block(p+V((.051,0.,-.034)),(.019,width-.014,.016),STRIP,edge=.003,axis=1)


def brackets(work):
    lower=work.add("额枋 · 护口","M")
    side=work.add("额枋 · 木栓与压边","D")
    pin=work.add("额枋 · 铜销","F")
    for s in (-1.,1.):
        y=BAY*s
        width=3.307-CENTER-.259
        lower.block((3.112,y,3.424),(.032,width,.149),BEAM,edge=.007,axis=1,tex=(s*.984,y))
        bead(side,(3.129,y,3.429),width-.056,.121,.019,.017,STILE,edge=.004)
        lower.block((3.129,y,3.43),(.005,width-.107,.076),RED,edge=.0017,axis=1,tex=(s*.841,y))
        for u in (-1.,1.):
            center=V((3.132,y+u*(width*.5-.079),3.427))
            side.spindle(center,((-.004,.012),(.003,.013),(.005,.01)),RING,axis=X,count=10,caps=2)
        for z,x,w,h,finish in ((3.26,3.143,.017,.024,STRIP),(3.292,3.13,.018,.033,BEAM),
                              (3.353,3.121,.012,.013,SHOE)):
            side.block((x,y,z),(w,width-.019,h),finish,edge=.003,axis=1,tex=(x,y))
    for y in (-3.307,-CENTER,CENTER,3.307):
        tab=Bay(V((2.994,y,3.531)),Y)
        # A shoulder seats the lintel at each post. The short plugs are
        # located at the original bracket's opposing tenons, not at random.
        table=tab(0,.077,-.292)
        lower.block(table,(.217,.347,.069),BEAM,edge=.011,axis=1,tex=(y,.512))
        side.block(table+V((.009,0,-.028)),(.199,.302,.036),STILE,edge=.006,axis=1,tex=(y,.719))
        for k in (-1.,1.):
            middle=tab(k*.243,.196,-.131)
            if abs(y)>3. and k*y>0.:continue
            side.pipe(middle+X*.052,middle+X*.067,.016,RING,count=12,caps=2)
            pin.pipe(middle+X*.066,middle+X*.07,.0072,DARK,count=10,caps=2)
            anchor=tab(.071*k,.369,-.068)
            side.pipe(anchor-Y*(k*.009),anchor+Y*(k*.011),.018,RING,count=12,caps=2)
    # Replace the short vertical seal below the sill as a raised threshold
    # only a few mm high; there is no obstacle across the walk proxy.
    lower.block((3.443,0,.0002),(.049,2.161,.0063),HAND,axis=1,edge=.002)


def restock(obj):
    """Decorrelate adjacent boards. Correct the U direction of carved cheeks."""
    mesh=obj.data
    uv=mesh.uv_layers.active.data
    matrix=obj.matrix_world
    def end_grain(f):
        if RING.name not in mesh.materials:
            mesh.materials.append(RING.material())
            if 'wl_color' not in mesh.color_attributes:
                layer=mesh.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
                layer.data.foreach_set('color',array('f',(1.,))*4*len(mesh.vertices))
        f.material_index=mesh.materials.find(RING.name)
    for p in pieces(obj):
        rng=shifted(p,obj.name)
        offset=V((rng.random()*2.91,rng.random()*1.218))
        spans='回折' in obj.name and len(p.points)==48
        if spans:
            mids=[sum((matrix@q.co for q in p.points[j:j+8]),V())*.125 for j in range(0,48,8)]
            lengths=list(dist(mids))
        for i,f in enumerate(p.faces):
            m=mesh.materials[f.material_index]
            part=m['wl_part']
            if not 501<=part<=515: continue
            if part not in (502,503,504,505,514):continue
            normal=(matrix.to_3x3()@f.normal).normalized()
            center=p.c
            direction=None
            if spans:
                j=i//8
                center=mids[j]
                direction=(mids[j+1]-mids[j]).normalized()
            elif '柱枋' in obj.name and m['wl_kind']==5:
                # The shaped support is cut out of a board. Its grain runs
                # along the shoulder, never across the thickness of the board.
                direction=X if p.size.x>p.size.y or obj.name.endswith(' · F') else Y
            elif '折栏' in obj.name and p.size.y>1.:
                direction=Y
            elif '倚栏' in obj.name and p.size.x>1.:
                direction=X
            elif part==504:
                direction=Z if p.size.z>p.size.x else X
            if direction is None:
                for q in f.loop_indices:
                    uv[q].uv+=offset
                continue
            longitudinal=direction-normal*normal.dot(direction)
            cap=longitudinal.length<.24
            if cap:
                end_grain(f)
                longitudinal=(Z if abs(normal.z)<.71 else X).copy()
                longitudinal-=normal*normal.dot(longitudinal)
            longitudinal.normalize()
            across=normal.cross(longitudinal).normalized()
            for q in f.loop_indices:
                pos=matrix@mesh.vertices[mesh.loops[q].vertex_index].co-center
                coord=V((pos.dot(longitudinal),pos.dot(across)))
                if not cap:
                    coord+=offset
                    if spans:coord.x+=lengths[i//8]
                uv[q].uv=coord
    mesh.update()


def apply(work):
    replace_posts(work)
    for side in (-1,1):
        panels(work,side,151+side)
    rails(work)
    brackets(work)
    for o in list(bpy.context.scene.objects):
        if 'wl_asset' in o and o.name.startswith(("下层 · 东", "东 · 折栏", "东 · 转角", "白台 · 杉木地坪")):
            restock(o)

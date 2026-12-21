"""Dressed rolls, open drains and moulded stops fitted onto the old roof bed."""
from math import cos,sin,pi,tau
from random import Random
import bpy
from fitting import X,Y,Z,V,Bay,TILE,new_finish,cut,pieces,shifted,dist,tint_range
from registration import LOWER,STAGE
from tiling import Plane

# The fitted 27 lanes respect the original end positions, corner blades and
# hip cuts. Farther out, keep the curved wing assemblies and fix their UVs.
HALF=13
PITCH=LOWER['depth']/round(LOWER['depth']/.229)
LEVEL=LOWER['eave']-STAGE
ROOF=Plane(Bay(Z*LEVEL,Y),LOWER['depth'],LOWER['width'],LOWER['top'][1],
           LOWER['top'][0],LOWER['summit']-LOWER['eave'],LOWER['sweep'],
           pitch_a=.487,heel=2.39)
# Start from the common tile material. After the profile edit, east_courses
# tags these two families 518/519, keeping the old hips and bedding on 507.
CROWN=tuple(new_finish(507,f'筒瓦 {i}',c,TILE,.57) for i,c in enumerate((
    0x656767,0x6D6F6D,0x777773,0x70716C,0x676962,0x787973,0x646661)))
BOTTOM=tuple(new_finish(507,f'板瓦 {i}',c,TILE,.69) for i,c in enumerate((
    0x626561,0x696C66,0x787772,0x606461,0x6D706B)))
CLAY=tuple(new_finish(508,f'勾头 {i}',c,TILE,.59) for i,c in enumerate((
    0x565A59,0x5D615F,0x595D58,0x61645D)))
LIP=new_finish(508,'瓦唇',0x72746F,TILE,.54)
TONGUE=new_finish(508,'滴水',0x676B67,TILE,.68)


def mould(work,i,rng):
    """Shallow casting and raised rim on a dark fired disc, no heraldry."""
    x=i*PITCH
    seal=work.add("下檐 · 瓦当","M")
    rim=work.add("下檐 · 勾头收口","F")
    gauge=rng.uniform(.074,.077)
    center=ROOF.at(x,0.)+X*rng.uniform(.066,.069)+Z*rng.uniform(.001,.003)
    angle=rng.uniform(-.12,.12)
    direction=V((1.,0.,.032)).normalized()
    face=rng.choice(CLAY)
    start=len(seal.vertices)
    stamp=(rng.uniform(-1.,1.),rng.uniform(-.31,.31))
    seal.spindle(center,((-.069,.978*gauge),(.014,gauge),(.021,gauge*.956),(.024,gauge*.89)),
                 face,axis=direction,count=24,tex=stamp,angle=angle,caps=2)
    tint_range(seal,start,lambda p:.978+min(.022,(p.z-center.z)*.64))
    # Shift the planar cap UV as well as the wrapped sides. The last face
    # is the only end cap. Its UV remains metric in the casting plane.
    for j in range(len(seal.uv)-2*len(seal.polygons[-1]),len(seal.uv),2):
        seal.uv[j]+=stamp[0]
        seal.uv[j+1]+=stamp[1]
    rim.spindle(center,((.022,gauge*.904),(.028,gauge*.865),(.029,gauge*.782),(.022,gauge*.751)),
                LIP,axis=direction,count=24,caps=0,tex=stamp,angle=angle)
    offset=direction.cross(Y)
    # Eight tapered lobes end in a boss cast in the same clay.
    # This motif is inferred. The photographs cannot identify an emblem.
    outline=((.011,0.),(.02,-.007),(.031,-.01),(.04,-.007),(.048,0.),
             (.04,.007),(.031,.01),(.02,.007))
    for j in range(8):
        a=tau*j/8.+angle
        along=Y*cos(a)+offset*sin(a)
        across=direction.cross(along)
        points=[center+along*l+across*d+direction*.0238 for l,d in outline]
        points.append(center+along*.029+direction*.0287)
        indices=rim.ring(points)
        for v in range(8):
            face_ids=(indices[v],indices[(v+1)%8],indices[-1])
            uv=[(rim.vertices[t].dot(Y)+stamp[0],rim.vertices[t].dot(offset)+stamp[1]) for t in face_ids]
            rim.face(face_ids,uv,face,soft=True)
    rim.spindle(center,((.023,.013),(.026,.009),(.027,.006)),face,axis=direction,
                count=12,caps=2,tex=stamp,angle=angle)


def shield(work,y,rng):
    """A recessed drip face between rolls, draining into a single tip."""
    stock=work.add("下檐 · 滴水","D")
    rim=work.add("下檐 · 滴水下沿","F")
    point=ROOF.at(y,0.)+X*.05-Z*.022
    # The bead rises just 3 mm from the face. It follows the same sloping
    # perimeter and returns into the adjoining round seals.
    path=[(-.083,.026),(-.077,-.008),(-.059,-.034),(-.036,-.045),(-.019,-.052),
          (-.009,-.064),(0.,-.082),(.009,-.064),(.019,-.052),(.036,-.045),
          (.059,-.034),(.077,-.008),(.083,.026)]
    mat=rng.choice(CLAY)
    start=len(stock.vertices)
    stock.carved([point+Y*s+Z*z for s,z in path],X,.062,mat)
    tint_range(stock,start,lambda p:.91+.09*min(1.,abs(p.y-y)/.035))
    loops=[]
    for i,(s,z) in enumerate(path[1:-1]):
        a,b=path[i],path[i+2]
        tangent=V((0,b[0]-a[0],b[1]-a[1])).normalized()
        inward=X.cross(tangent).normalized()
        width=.009 if abs(s)>.01 else .004
        ctr=point+X*.0325+Y*(s*.891)+Z*(z*.881)
        loops.append([ctr+inward*q+X*u for q,u in ((-width*.5,-.003),(.5*width,-.003),
                         (.42*width,.001),(-width*.42,.001))])
    rim.sweep(loops,TONGUE,caps=0,tex=(rng.uniform(-.7,.88),rng.random()))


def pos(y,u,lift):
    """Measure the height normal to the local run."""
    t=u/ROOF.run
    a=ROOF.at(y,t)
    slope=(ROOF.at(y,t+.0001)-ROOF.at(y,t-.0001)).normalized()
    return a+V((slope.z,0.,-slope.x))*lift


def lay(work,i,rng,cover):
    """Sweep a continuous course through real overlap returns. A narrow
    step in the cross-section replaces a second shell hovering above it.
    """
    y=PITCH*(i if cover else i+.5)
    stock=work.add("下檐 · 筒瓦" if cover else "下檐 · 板瓦","D")
    width=rng.uniform(.074,.077) if cover else .061
    if not cover:
        profile=[(width*t,.014+.017*t*t) for t in (-1.,-.5,0.,.5,1.)]
    finish=CROWN if cover else BOTTOM
    principal=rng.choice(finish)
    start=rng.uniform(-.073,-.065) if cover else -.057
    upper=min(.85,ROOF.clip(abs(y)+width))
    length=upper*ROOF.run
    count=15 if cover else 9
    cuts=[start]+[start+(length-start)*j/count+rng.uniform(-.019,.019) for j in range(1,count)]+[length]
    stations=[(start,0.)]
    materials=[]
    for j,x in enumerate(cuts[1:]):
        pigment=rng.choice(finish) if rng.random()<.56 else principal
        if j:
            thickness=rng.uniform(.009,.013) if cover else rng.uniform(.006,.009)
            stations.extend(((cuts[j]+.001,thickness*.78),(cuts[j]+.006,thickness)))
            materials.extend((finish[0],pigment))
        stations.append((x-.003 if j<count-1 else x,rng.uniform(-.0009,.0011)))
        materials.append(pigment)
    rows=[]
    for u,raise_by in stations:
        if cover:
            # The overlap grows normal to the cylinder. A vertical-only lip
            # would shear the grain at the steep sides of each roll.
            radius=width+raise_by
            rows.append([pos(y-radius*cos(pi*t/8),u,.995*radius*sin(pi*t/8)-.0035)
                         for t in range(9)])
        else:
            rows.append([pos(y+off,u,z+raise_by) for off,z in profile])
    # Per-course origin. Integrated length keeps UV density through the lip.
    coords=[]
    lengths=list(dist([r[len(r)//2] for r in rows]))
    start_v=rng.uniform(-1.63,1.27)
    for j,row in enumerate(rows):
        if cover:
            coords.append([(lengths[j],start_v+(k-4)*pi*(width+.005)/8.) for k in range(9)])
        else:
            coords.append([(lengths[j],v+start_v) for v in dist(row)])
    first=len(stock.vertices)
    stock.patch(rows,principal,soft=True,faces=materials,uv=coords)
    for j,row in enumerate(rows):
        t=stations[j][0]
        for k,p in enumerate(row):
            # Runoff is confined to the channel and lower lip, with a small
            # variation in kiln temperature between opposite sides of a roll.
            q=(p.y-y)/width
            flow=(1.-abs(q))**2*(.02 if cover else .125)
            road=max(.0,1.-(t+.057)/.119)
            pigment=.996+.022*q-.042*road-flow
            stock.tints[first+j*len(row)+k]=(pigment,pigment+.011*flow,pigment+.03*flow)


def correct_wing(obj):
    """Unskew the remaining plane at each hip-clipped triangle strip."""
    mesh=obj.data
    uv=mesh.uv_layers.active.data
    for p in pieces(obj):
        rng=shifted(p,obj.name)
        offset=V((rng.uniform(-.7,.43),rng.uniform(-.51,.97)))
        for f in p.faces:
            mat=mesh.materials[f.material_index]
            if not 501<=mat['wl_part']<=515:continue
            if mat['wl_part']==507 and '瓦' in obj.name and len(f.vertices)==4:
                ids=list(f.loop_indices)
                a,b,c,d=[obj.matrix_world@mesh.vertices[mesh.loops[k].vertex_index].co for k in ids]
                normal=(obj.matrix_world.to_3x3()@f.normal).normalized()
                u=((d-a)+(c-b)).normalized()
                u=(u-normal*u.dot(normal)).normalized()
                v=u.cross(normal).normalized()
                if abs(u.dot(v))<.001 and u.length>.99 and v.length>.99:
                    # Keep approximate continuity along a wing roll, but use
                    # orthogonal local axes where its leading edge is clipped.
                    start=uv[ids[0]].uv.copy()+offset
                    for k,pos in zip(ids,(a,b,c,d)):
                        uv[k].uv=start+V(((pos-a).dot(u),(pos-a).dot(v)))
                    continue
            for q in f.loop_indices:uv[q].uv+=offset
    mesh.update()


def apply(work):
    for k in ("M","F"):
        bpy.data.objects.remove(bpy.data.objects["下檐 · 东瓦 · 筒瓦当 · "+k],do_unlink=True)
    for k in ("M","D","F"):
        old=bpy.data.objects["下檐 · 东瓦 · "+k]
        def replace(p):
            mat=old.data.materials[p.faces[0].material_index]
            if mat['wl_kind']!=7:return False
            return abs(p.c.y)<PITCH*(HALF+.15)
        cut(old,replace)
        correct_wing(old)
    for k in ("S","M","D"):
        correct_wing(bpy.data.objects["下檐 · 东坡 · "+k])
    for i in range(-HALF,HALF+1):
        rng=Random(7919+1741*i)
        mould(work,i,rng)
        lay(work,i,rng,True)
        if i<HALF:
            lay(work,i,rng,False)
            shield(work,PITCH*(i+.5),rng)

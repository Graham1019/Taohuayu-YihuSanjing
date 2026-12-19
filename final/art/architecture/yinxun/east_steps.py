"""Six ashlar steps and two closed stone cheeks on the registered ramp."""
import bpy
import bmesh
from math import exp, sin
from fitting import Y,Z,V,STONE,new_finish,tint_range,dist,profile

FRONT = 5.160
BACK = 3.468
RISE = .787 / 6.
RUN = (FRONT - BACK) / 6.
SPLITS = (.223,-.326,.217,-.292,.267,-.198)
SLOPE = RISE / RUN
RAMP = lambda x: (BACK-x) * SLOPE

BOND = new_finish(510,"灰缝",0x969389,STONE,.83)
FACES = tuple(new_finish(510,f"踢面 {i}",c,STONE,.79) for i,c in enumerate((0xAEA99C,0xA9A99F,0xB5B0A3)))
TREADS = tuple(new_finish(511,f"踏面 {i}",c,STONE,.66) for i,c in enumerate((0xB7B6AB,0xB5B4A6,0xBCBBAF)))
EDGE = new_finish(512,"踏步圆唇",0xB6B4A8,STONE,.67)
BASE = new_finish(513,"象眼石",0xA29E92,STONE,.81)
CAP = new_finish(513,"压面",0xC6C4B7,STONE,.73)
FOOT = new_finish(513,"落头石",0xB7B5A8,STONE,.77)


def step(stock, i, a,b, shade):
    """A thin shadow reveal, eased nose, then the seat of the next riser.

    Positive V is inward (-X) on the tread and measured down from the lip
    with a negative sign on the riser. U remains zero at the flight centre.
    """
    nose = FRONT-i*RUN
    level = -(5-i)*RISE
    # (distance behind leading arris, height from top, finish above)
    heel=RUN+(.003 if i<5 else -.001)
    face=FACES[shade]
    top=TREADS[shade]
    # Return the riser into a narrow flush bed. The undercut meets the
    # upper, broader round through two short changes in curvature.
    section=((.007,-RISE-.012,BOND),(.007,-RISE+.0015,BOND),(.004,-RISE+.0045,face),
             (.0038,-.113,face),(.0036,-.076,face),(.0033,-.063,face),
             (.0026,-.058,face),(.0002,-.054,EDGE),(-.0038,-.052,EDGE),
             (-.008,-.0511,EDGE),(-.0118,-.0491,EDGE),(-.0142,-.0454,EDGE),
             (-.0155,-.039,EDGE),(-.0153,-.022,EDGE),(-.0142,-.015,EDGE),
             (-.012,-.0096,EDGE),(-.009,-.0053,EDGE),(-.0051,-.0024,EDGE),
             (.0006,-.0007,EDGE),(.006,0.,top),(.063,0.,top),(.162,0.,top),
             (heel-.016,0.,top),(heel-.004,0.,top),(heel-.001,-.0008,top),
             (heel,-.0028,BOND),(heel,-.038,BOND))
    lines = [a,a+.003,a+.008]+[a+(b-a)*t/14. for t in range(1,14)]+[b-.008,b-.003,b]
    uv_v=list(dist([V((r,z)) for r,z,_ in section]))
    datum=next(j for j,(_,_,paint) in enumerate(section) if paint==top)
    rows, uv, pigment = [], [], []
    for j,(d,z,_) in enumerate(section):
        row, st, colors = [], [], []
        for y in lines:
            seam=max(0.,1.-min(abs(y-a),abs(b-y))/.006)
            path=exp(-((y-.035*sin(i*2.))/.597)**4)
            # A wider contact patch behind the lip and two soft tracks.
            lane=.47+.53*sin(6.61*y+.197*i)**2
            rub=path*lane*exp(-((d-.038)/.121)**2)
            rounded=max(0.,min(1.,(z+.053)/.036))
            leading=exp(-((z+.023)/.027)**4)*exp(-(d/.029)**2)
            # Millimetric dressing differences between stones. A maintained
            # front has no broken corners or repeated notch pattern.
            tool=.00057*sin(y*16.33+i*3.26)+.00031*sin(y*31.2-shade*2.89)
            wear=.00305*rub*rounded+tool*.42*leading*min(1.,-z/.006)
            drop=.0031*seam*rounded
            dent=(.0015*seam if j<=17 else 0.)+leading*(.0026*rub+tool)
            row.append(V((nose-d-dent,y,level+z-wear-drop)))
            st.append((y,uv_v[j]-uv_v[datum]+.006))
            lower=1. if j<2 else .58 if j==2 else 0.
            gutter=max(0.,min(1.,(abs(y)-.82)/.24))
            wet=(.03+.075*lower+.075*gutter+.13*seam)
            dust=(.041*sin(y*13.57+i*8.1)+.028*sin(y*29.-i))*max(gutter,lower)
            pol=.027*rub
            colors.append((1.-wet+dust+pol,1.-wet*.92+dust+pol,1.-wet*.96+dust+pol))
        rows.append(row);uv.append(st);pigment.append(colors)
    start=len(stock.vertices)
    stock.patch(rows,top,soft=True,uv=uv,faces=[m for d,z,m in section[:-1]])
    for q,color in enumerate(c for stripe in pigment for c in stripe):
        stock.tints[start+q]=color
    # Return the two side faces into the grout and close the recessed joint.
    width=len(lines)
    for k in (0,width-1):
        ids=[start+i*width+k for i in range(len(rows))]
        points=[stock.vertices[k] for k in ids]
        if k!=0: ids.reverse();points.reverse()
        stock.face(ids,[(p.x,p.z) for p in points],FACES[shade])


def side_block(stock, rows, material, seed):
    """A sloping upper arris and vertical side cuts need distinct projections."""
    start=len(stock.polygons)
    first=len(stock.vertices)
    count=len(rows[0])
    stock.sweep(rows,material,caps=0)
    # Quad end cuts preserve the intermediate daylight sampling levels.
    # Each section starts at bottom left and winds around the right edge.
    for base,flip in ((first,True),(first+(len(rows)-1)*count,False)):
        for k in range(count//2-1):
            cut=(base+(-k)%count,base+1+k,base+2+k,base+(-k-1)%count)
            stock.face(cut[::-1] if flip else cut,[(0.,0.)]*4,material)
    offset=2*sum(len(f) for f in stock.polygons[:start])
    for face in stock.polygons[start:]:
        a,b,c=(stock.vertices[i] for i in face[:3])
        n=(b-a).cross(c-a).normalized()
        # The cut ends are vertical. On the slope the natural axes
        # are cross stair and distance along the covering stone.
        u = V((n.y,-n.x,0.)).normalized()
        if u.x<-.5 or abs(u.x)<.5 and u.y<0:
            u=-u
        v = Z
        if abs(n.z)>.4:
            u,v=V((n.z,0.,-n.x)).normalized(),Y
        for i in face:
            p=stock.vertices[i]
            stock.uv[offset]=p.dot(u)+seed
            stock.uv[offset+1]=p.dot(v)
            offset+=2


def cheek(work, sign):
    """Continuous backing with segmented outer dressing and fitted end block."""
    y = 1.203*sign
    bed = work.add('登级 · 侧石坐浆','S')
    course = work.add('登级 · 侧石','M')
    trim = work.add('登级 · 压顶收口','D')
    section=[]
    for x in (3.453,5.19):
        bottom = -.836
        top = RAMP(x)+.147
        section.append([V((x,y+s,z)) for s,z in ((-.102,bottom),(.102,bottom),(.102,top),(-.102,top))])
    side_block(bed,section,BOND,y)
    # Support is fitted into the raised foot blocks at the dry landing.
    for i,(a,b) in enumerate(((3.443,4.278),(4.282,5.112))):
        rows=[]
        # Both endpoints of a large side face lie inside the footing and
        # cap. Interpolating baked light between just those points turned
        # the exposed cheek almost black. Sample the reveal under the
        # overhang and both sides of each step without changing its shape.
        stations=[a,a+.007,b-.007,b]
        for k in range(1,7):
            nose=FRONT-RUN*k
            for off in (-.093,-.018,.044,.125):
                if a+.018<nose+off<b-.018:stations.append(nose+off)
        for x in sorted(stations):
            face=min(1.,min(x-a,b-x)/.007)
            z0=-.819
            z1=RAMP(x)+.154
            half=.108-.002*(1-face)
            levels=(z0,z0+.051,.5*(z0+z1-.047),z1-.098,z1-.064,z1-.033,z1)
            row=[V((x,y-half,z0))]
            row.extend(V((x,y+half,z)) for z in levels)
            row.extend(V((x,y-half,z)) for z in levels[:0:-1])
            rows.append(row)
        first=len(course.vertices)
        side_block(course,rows,BASE,y+1.527*i)
        tint_range(course,first,lambda p:.86+.13*min(1.,(p.z+.82)/.165))
    # The top stone is cut to a vertical seam. Its lower edge interlocks
    # with the face. The rear and front cuts never float above their seats.
    for i,(a,b) in enumerate(((3.454,4.484),(4.488,5.088))):
        rows=[]
        for x in (a,a+.004,b-.004,b):
            ax=min(1.,min(x-a,b-x)/.004)
            rows.append([V((x,y+u,RAMP(x)+z+.171-.003*(1.-ax)))
                         for u,z in profile(.230,.061,.007)])
        first=len(trim.vertices)
        trim.sweep(rows,CAP,tex=(y+1.597*i,.312),caps=3)
        tint_range(trim,first,lambda p:.905 if abs(p.y-y)>.111 else .991)
    # The slight step encloses the front cut of the descending spar.
    block=[]
    for h,r,b in ((-.815,.118,.011),(-.612,.118,.011),(-.592,.114,.009),
                  (-.57,.113,.009),(-.56,.103,.007)):
        block.append([V((5.187+x,y+v,h)) for x,v in profile(2.*(r-.012),2.*r,b)])
    start=len(course.vertices)
    course.sweep(block,FOOT,soft=True,tex=(0.,y),lengths=list(dist([V((p[0].x,p[0].z)) for p in block])))
    tint_range(course,start,lambda p:.81+.19*min(1.,(p.z+.82)/.192))


def apron():
    """Add daylight samples inside the existing east face of the plaster.

    The surrounding cuts, UV scale, slot, colour and footprint all stay in
    place. The original four corners are under the two mouldings. Keep the
    shared boundary intact and meet it with a thin fan behind each trim.
    """
    obj=bpy.data.objects["白台 · 悬挑粉壁 · S"]
    bm=bmesh.new()
    bm.from_mesh(obj.data)
    face,=[f for f in bm.faces if f.normal.x>.999 and
           all(abs((obj.matrix_world@v.co).x-BACK)<.0001 for v in f.verts)]
    slot=face.material_index
    layer=bm.loops.layers.uv.active
    old={loop.vert:loop[layer].uv.copy() for loop in face.loops}
    corners=sorted(old,key=lambda p:(p.co.z,p.co.y))
    bl,br,tl,tr=corners
    uv=old[bl]
    datum=obj.matrix_world@bl.co
    inverse=obj.matrix_world.inverted()
    bmesh.ops.delete(bm,geom=[face],context='FACES_ONLY')
    def polygon(points):
        new=bm.faces.new(points)
        new.material_index=slot
        for loop in new.loops:
            p=obj.matrix_world@loop.vert.co-datum
            loop[layer].uv=uv+V((p.y,-p.z))
    def edge(a,b,line):
        mid=len(line)//2
        polygon((a,b,line[mid]))
        for j in range(len(line)-1):
            polygon((a if j<mid else b,line[j+1],line[j]))
    cuts=[1.12,1.28,1.33,1.45,1.69,2.02,2.39,2.83,3.25,3.5]
    ys=[-u for u in cuts[::-1]]+[0.]+cuts
    levels=[-.892,-.81,-.766,-.71,-.57,-.423,-.31,-.222,-.165,-.126,-.11]
    grid=[[bm.verts.new(inverse@V((datum.x,y,z))) for y in ys] for z in levels]
    for lower,upper in zip(grid,grid[1:]):
        for j in range(len(ys)-1):
            polygon((lower[j],lower[j+1],upper[j+1],upper[j]))
    edge(bl,br,grid[0])
    edge(br,tr,[row[-1] for row in grid])
    edge(tr,tl,grid[-1][::-1])
    edge(tl,bl,[row[0] for row in grid[::-1]])
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()


def apply(work):
    apron()
    for key in 'SMD':
        ob=bpy.data.objects[f'白台 · 东登级 · {key}']
        bpy.data.objects.remove(ob,do_unlink=True)
    floor=work.add('登级 · 砌体','S')
    # Bearing core retained through distance culling. Its incline is hidden
    # by the dressed steps; the walk collision is the original C++ plane.
    side_block(floor,[[V((x,y,h)) for y,h in ((-1.107,-.857),(1.107,-.857),(1.107,RAMP(x)-.027),(-1.107,RAMP(x)-.027))]
                 for x in (3.45,5.157)],BOND,.3)
    for i,split in enumerate(SPLITS):
        # Base fit for the 4 mm joints. east_grout replaces the two narrow
        # blocks with a profiled bed and keeps the transverse bedding.
        slab=work.add(f"登级 · 第{i+1}步",'M')
        seam=work.add("登级 · 细缝",'M')
        for k,(a,b) in enumerate(((-1.102,split-.002),(split+.002,1.102))):
            step(slab,i,a,b,(i+2*k)%3)
        nose=FRONT-i*RUN
        level=-(5-i)*RISE
        seam.block((nose-.1475,split,level-.085),(.279,.012,.147),BOND)
        # Temporary packing behind the nose in the first fit.
        seam.block((nose-.003,split,level-.030),(.021,.011,.035),BOND)
        # Close the shallow join where the next riser meets the step.
        seam.block((FRONT-(i+1)*RUN-.004,0.,level-.0295),(.026,2.19,.052),BOND)
    for side in (-1.,1.):
        cheek(work,side)

"""Lotus receptacles. Actual sockets, retained seed, torn cup and senescent petiole."""
from math import pi, tau, cos, sin
from random import Random
from mathutils.geometry import delaunay_2d_cdt
from atelier import Sheet, V, Z, unit

LABELS={'spentcap':'翻莲 · 疏子','maturecap':'新莲 · 留子'}
KEYS=list(LABELS)
DETAIL={'spentcap':((.178,-.114,.836),(.566,-.411,.623),.323),
        'maturecap':((.07,.058,.936),(.677,-.276,.713),.352)}
EVIDENCE='岳湖 · _K1A1603、_K1A1595 的残梗上方仅能辨出轮廓。莲房近景、梗弧、莲孔数均为推定。'

def create(name,lod,root,materials):
    ripe=name=='maturecap'
    axis=unit(V((.429,.083,.881) if ripe else (.826,-.381,.44)))
    u=unit(axis.cross(Z))
    v=axis.cross(u)
    radius=.0612 if ripe else .0524
    center=V((.07,.058,.936) if ripe else (.178,-.114,.836))
    stalk,cap,well,nut=[Sheet(52) for _ in range(4)]
    def lift(x,y,z):
        # Shared chart for the flared cone, crown and vertical walls.
        return center+radius*(u*(x+.036*y)+v*y*.932+axis*z)
    def plate(x,y):
        return .038*(1.-x*x-y*y)+.025*sin(5.767*x)*cos(4.713*y)-.039*x*y
    def vertex(mesh,x,y,z,dye,uv,part):
        return mesh.v(lift(x,y,z),dye,uv,part)
    def wrap(mesh,lo,hi,inward=False):
        for i in range(len(lo)-1):
            a,b=lo[i:i+2]
            c,d=hi[i:i+2]
            if not inward: mesh.face(a,b,d,c)
            else: mesh.face(a,c,d,b)

    pivot=center-axis*(.931*radius)
    path=[-.135*Z,V((-.034,.014,.121)),V((-.037,.031,.271)),
          V((-.029,.042,.439)),V((.013,.021 if ripe else -.017,.582)),pivot-.097*axis-.138*Z,
          pivot-.033*axis,pivot]
    if lod==1:path=[path[i] for i in (0,1,3,4,5,6,7)]
    if lod==2:path=[path[i] for i in (0,3,5,7)]
    if lod>2:path=[path[0],path[4],path[-1]]
    def dye(t,p):
        return V((.368,.489,.224))*(.593+.441*t)
    stalk.strand(path,[.00637-.00213*sin(i*pi/(len(path)-1)) for i in range(len(path))],
                 (9,5,2,1,1)[lod],dye,steps=2 if not lod else 1,grain=.144,part=.32)
    ns=(64,32,16,9,6)[lod]
    base=V((.447,.541,.211) if ripe else (.498,.416,.191))
    pale=V((.746,.766,.317) if ripe else (.741,.637,.33))
    def rim(i):
        a=tau*(i%ns)/ns
        r=1.+.041*sin(5*a+.35)+.013*sin(11*a+.631)
        return V((r*cos(a),r*sin(a)))
    bands=[(.071,-1.128),(.134,-.988),(.223,-.888),(.385,-.736),
           (.694,-.544),(.909,-.39),(1.026,-.221),(1.061,-.083),
           (1.041,-.033),(1.,0.)]
    mask=((0,1,2,3,4,5,6,7,8,9),(0,2,4,6,7,9),(0,4,7,9),(0,6,9),(0,9))[lod]
    old=None
    for b in mask:
        scale,z=bands[b]
        ring=[]
        for i in range(ns+1):
            x,y=rim(i)*scale
            a=i/ns*tau
            tone=(.892+.082*sin(17*a+z*.813)+.063*sin(8*a+z))*base.lerp(pale,(b/9.)**2.6)
            ring.append(vertex(cap,x,y,z+plate(x,y),tone,(i/ns,b*.117),.51))
        if old:wrap(cap,old,ring)
        old=ring
    # Natural central + irregular two whorls on the full specimen.
    random=Random(23851 if ripe else 3593)
    seats=[(.021,-.052,.124,ripe)]
    for ring,(count,r,d) in enumerate(((5,.344,.113),(10 if ripe else 9,.713,.132))):
        for i in range(count):
            a=tau*i/count+.736*ring+random.uniform(-.084,.084)
            a0=r+random.uniform(-.024,.026)
            seed=(i+3*ring)%5
            seats.append((a0*cos(a),a0*sin(a),d*random.uniform(.863,1.097),seed<(4 if ripe else 1)))
    q=(12,7,4,0,0)[lod]
    points=[rim(i) for i in range(ns)]
    ids=[-1]*ns
    edges=[(i,(i+1)%ns) for i in range(ns)]
    if q:
        for j,(x,y,r,filled) in enumerate(seats):
            start=len(points)
            edges.extend([(start+i,start+(i+1)%q) for i in range(q)])
            points.extend([V((x+r*cos(tau*i/q),y+r*sin(tau*i/q))) for i in range(q)])
            ids.extend([j]*q)
    else:
        points.append(V((.03,-.091)))
        ids.append(-1)
    coords,_,faces,orig,_,_=delaunay_2d_cdt(points,edges,[],1,.000001)
    assert len(coords)==len(points) and all(len(g)==1 for g in orig)
    verts=[]
    for orig_i in orig:
        x,y=points[orig_i[0]]
        color=pale*(.821+.077*sin(7.12*x)+.073*cos(y*22.116))
        verts.append(vertex(cap,x,y,plate(x,y),color,(x*.429+.5,y*.429+.5),.53))
    for face in faces:
        a,b,c=[ids[orig[i][0]] for i in face]
        if a==b==c and a>=0:continue
        cap.face(*(verts[i] for i in face))
    if q:
        for j,(x,y,r,filled) in enumerate(seats):
            old=None
            # Ring follows the exact opening in the crown, a short cuff,
            # a bevelled wall and a dark recessed floor.
            for k,(f,z,clr) in enumerate(((1.,0.,.82),(.903,.017,.996),(.823,-.019,.706),
                                          (.714,-.132,.238),(.512,-.219,.106))):
                if k not in ((0,1,2,3,4),(0,2,4),(0,4))[lod]:continue
                ring=[]
                for i in range(q+1):
                    a=tau*(i%q)/q
                    dx,dy=x+r*f*cos(a),y+r*f*sin(a)
                    ring.append(vertex(well,dx,dy,plate(dx,dy)+z,pale*clr,(i/q,k*.237),.61))
                if old:wrap(well,ring,old,inward=True)
                old=ring
            floor=vertex(well,x,y,plate(x,y)-.24,base*.13,(.5,1.),.61)
            for i in range(q):well.face(floor,old[i],old[i+1])
            if not filled:continue
            rings=((.568,-.173),(.68,-.09),(.635,-.026),(.419,.028),(.186,.049))
            old=None
            for k,(f,z) in enumerate(rings):
                if k not in ((0,1,2,3,4),(0,1,3),(0,3))[lod]: continue
                ring=[]
                for i in range(q+1):
                    a=tau*(i%q)/q
                    dx,dy=x+r*f*cos(a),y+r*f*sin(a)
                    color=V((.762,.731,.369) if ripe else (.318,.299,.179))
                    ring.append(vertex(nut,dx,dy,plate(dx,dy)+z,color*(.57+.113*k),(i/q,k*.21),.66))
                if old:wrap(nut,old,ring)
                old=ring
            point=vertex(nut,x,y,plate(x,y)+.054,base*.617,(.5,1.),.66)
            for i in range(q):nut.face(point,old[i],old[i+1])
    key=f'{name}-{lod}'
    objs=[]
    for label,sheet in zip(('花托梗','翻口座','莲穴','留籽'),(stalk,cap,well,nut)):
        ob=sheet.finish(label+' · '+key,root,key,materials)
        if ob:
            if sheet==well:ob.data.set_sharp_from_angle(angle=.91)
            objs.append(ob)
    return objs[0]

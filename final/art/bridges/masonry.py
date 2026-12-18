"""Stone-by-stone arch construction. No planes across the free opening."""
import math
from stonework import Shell, projected

# Slightly wider springers and a wider keystone. The sequence is a modelling
# decision. The surviving view does not resolve every joint below the water.
WIDTHS = (1.13, 1.01, .94, 1.02, 1.1, .91, .82, 1.07, .95, 1.11, .88, .99, 1.04,
          1.07, 1.25, 1.05, .94, .97, .91, 1.09, 1.01, .87, 1.03, .9, 1.11,
          .98, 1.04, 1.0, 1.14)


def divisions(widths=WIDTHS):
    total = sum(widths)
    values = [-math.pi/2]
    for w in widths:
        values.append(values[-1] + w*math.pi/total)
    values[-1] = math.pi/2
    return list(zip(values, values[1:]))


def radial(theta, radius, spring, z):
    return radius*math.sin(theta), spring+radius*math.cos(theta), z


def arc(a, b, count):
    return [a + (b-a)*i/count for i in range(count+1)]


def intrados(shell, spring, radius, side, a, b, za, zb, face, joint,
             tint=1., loops=3, gap=.0028, bevel=.0038, radial_caps=False):
    """One solid barrel stone with a rolled return into each mortar joint.

    The inner face retains the runtime convention u = transverse / half width,
    v = circular arc length in metres. Native profile UV for the end faces.
    """
    a, b = a+gap*.5/radius, b-gap*.5/radius
    inner = arc(a+bevel/radius,b-bevel/radius,loops)
    za, zb = za+gap/2, zb-gap/2
    def section(z, edge):
        # Start and end at the back. The middle track is a circular running face.
        return [(a,radius+.041,z), (a,radius+bevel+edge,z),
                *[(t,radius+edge,z) for t in inner],
                (b,radius+bevel+edge,z), (b,radius+.041,z)]
    def st(p):
        t, _, z = p
        return z/side, (t+math.pi/2)*radius
    tracks = [section(za,bevel),section(za+bevel,0.),
              section(zb-bevel,0.),section(zb,bevel)]
    rings = [shell.line([radial(t,r,spring,z) for t,r,z in track], tint) for track in tracks]
    for ring in (rings[0], rings[-1]):
        if not radial_caps:
            shell.face(ring,joint)
            continue
        # Arc samples 2..5 form a concave return. A generic n-gon cut
        # leaves a nearly collinear ear on Suolan in world-space floats.
        # Join each half to the rear corner, keeping all eight boundary
        # samples, both chamfers and exactly the same triangle count.
        assert len(ring)==8
        for i,j,k in ((0,1,2),(0,2,3),(0,3,7),(7,3,4),(7,4,5),(7,5,6)):
            a0,b0,c0=[shell.v[ring[u]] for u in (i,j,k)]
            area2=(b0[0]-a0[0])*(c0[1]-a0[1])-(b0[1]-a0[1])*(c0[0]-a0[0])
            assert area2>.0001
            shell.face((ring[i],ring[j],ring[k]),joint)
    for k, (r0,r1) in enumerate(zip(rings, rings[1:])):
        for i in range(len(r0)):
            j = (i+1) % len(r0)
            face_ids = (r0[i],r0[j],r1[j],r1[i])
            if 2 <= i < len(r0)-3:
                uv = [st(p) for p in (tracks[k][i],tracks[k][j],tracks[k+1][j],tracks[k+1][i])]
                shell.face(face_ids,face,uv,soft=k==1)
            else:
                shell.face(face_ids,joint)


def voussoir(shell, spring, radius, width, a, b, back, relief, face, return_stone,
             tint, loops=3, bevel=.008, gap=.0056, inset=.002):
    """A curved through wedge with individually variable relief and a soft arris."""
    a, b = a+gap/(2*radius), b-gap/(2*radius)
    outer = radius+width
    s = 1 if back > 0 else -1
    front = back + s*relief
    # Keep the back hidden inside the solid spandrel/barrel rather than
    # coincident with the barrel end. The front reaches the exact clear radius.
    tracks = [(back,a,b,radius+inset,outer-.003),
              (front-s*bevel,a,b,radius,outer),
              (front,a+bevel/radius,b-bevel/radius,radius+bevel,outer-bevel)]
    rings = []
    for z,t0,t1,r0,r1 in tracks:
        values = arc(t0,t1,loops)
        pts = [radial(t,r0,spring,z) for t in values]
        pts.extend(radial(t,r1,spring,z) for t in reversed(values))
        rings.append(shell.line(pts, tint))
    for row in range(2):
        aa, bb = rings[row], rings[row+1]
        for i in range(len(aa)):
            j = (i+1) % len(aa)
            shell.face((aa[i],aa[j],bb[j],bb[i]),return_stone,soft=(i!=loops and j!=0))
    for i in range(loops):
        for k in (0,2):
            ids = rings[k]
            u0,u1 = i/loops,(i+1)/loops
            indices=(ids[i],ids[i+1],ids[-2-i],ids[-1-i])
            if k==2:
                shell.face(indices,face,[(u0,0.),(u1,0.),(u1,1.),(u0,1.)])
            else:
                shell.face(indices,return_stone)
    return rings[-1]


def dress(obj, offsets):
    """Editable local sculpt pass. Only named rim vertices are displaced."""
    if not offsets:
        return
    obj.shape_key_add(name='新錾石面')
    key = obj.shape_key_add(name='不整边角 · 可回退')
    for index, amount in offsets:
        key.data[index].co += projected(amount)
    key.slider_min, key.slider_max, key.value = 0.,1.,1.


def spandrel(B, shell, stone):
    """Solid behind the individual facings. Hide a bearing gutter below each step."""
    p = B.r+.026
    values = [radial(t,p,B.spring,0.)[:2] for t in arc(-math.pi/2,math.pi/2,100)]
    values = [(-B.foot,B.spring), *values, (B.foot,B.spring)]
    top = [(u,B.floor(u)-.080) for u in (B.foot,B.half,-B.half,-B.foot)]
    # The wall reaches beyond the dressed blocks at both ends. Its underside
    # follows the opening; there is no backing rectangle through the arch.
    shell.extrude(values + top, .031-B.side, B.side-.031, stone)


def face_rows(B, shell, rng, side, stone, header):
    """Fan the courses onto the true ring, then cut alternate joints.

    The radial cut and descending deck can cross inside a row. Split only at
    the clipping vertices, preserving continuous stone where the deck flattens.
    """
    sign = -1. if side < 0 else 1.
    r = B.r+.166
    def left(y):
        return math.sqrt(max(0.,r*r-(y-B.spring)**2))
    def right(y):
        dy = B.crest-.143-y
        return min(B.foot, B.half+B.run*dy/(B.crest-B.level))
    def boundary(lo,hi,sign_x,cl,cr):
        # An axis-aligned cut later splits the polygon at a stretcher joint.
        inner = arc(lo,hi,4)
        pts = [(sign_x*left(y),y) for y in inner]
        outer = [hi,lo]
        if lo < B.level-.143 < hi:
            outer.insert(1,B.level-.143)
        pts.extend((sign_x*right(y),y) for y in outer)
        for axis, sense in ((cl,1),(cr,-1)):
            if not pts:
                break
            result=[]
            start=pts[-1]
            for end in pts:
                d0,d1 = sense*(start[0]-axis),sense*(end[0]-axis)
                if (d0 < 0.) != (d1 < 0.):
                    y = start[1]+(end[1]-start[1])*d0/(d0-d1)
                    result.append((axis,y))
                if d1 >= 0.:
                    result.append(end)
                start=end
            pts=result
        return [p for i,p in enumerate(pts) if math.dist(p,pts[i-1])>.0004]
    top = B.crest-.154
    crown = B.spring+r
    stations = [-.31,-.018,.196,.449,.683,.935,1.112,1.286,crown]
    # The smaller western crown is lower. Its last buttressing course needs
    # the same minimum depth of bed as the eastern one.
    stations = [y for y in stations[:-1] if y<crown-.109] + [crown]
    for x in (-1.,1.):
        for i,(lo,hi) in enumerate(zip(stations,stations[1:])):
            cut = [0.]
            if i==len(stations)-2:
                cut += [.81]
            elif i==len(stations)-3:
                cut += [1.28]
            elif i in (3,5):
                cut += [2.07-(i-3)*.162]
            cut += [B.foot]
            edges=sorted(q*x for q in cut)
            for j,(start,end) in enumerate(zip(edges,edges[1:])):
                pts=boundary(lo+.0037,hi-.0037,x,start+.0035,end-.0035)
                if len(pts)<3:
                    continue
                z = B.side+rng.uniform(.000,.010)
                tone=rng.uniform(.878,1.057)
                quarry(shell,pts,sign*(B.side-.058),sign*z,header if i==0 else stone,
                       tone, .62*i+.36*j, 1 if B.key=='east' else -1)
    # Above the keystone a long tapering cover stone spans both sides.
    quarry(shell,[(-right(crown)-.001,crown+.004),(right(crown)+.001,crown+.004),
                  (right(top),top),(-right(top),top)],sign*(B.side-.055),
                  sign*(B.side+.002),stone,.935,3.03)


def quarry(shell, outline, back, front, stone, tint, age, mirror=1):
    """A dressed but battered bed joint, preserving the course and true returns.

    All points are in a single local bridge frame. The few broad spalls are
    placed deliberately, independent of the seed used for the colour field.
    """
    sign = 1. if front > 0. else -1.
    def cross(a,b,c):
        return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    x = [p[0] for p in outline]
    y = [p[1] for p in outline]
    centre = (sum(x)/len(x),sum(y)/len(y))
    if all(cross(outline[i-1],b,centre)<0. for i,b in enumerate(outline)):
        outline = list(reversed(outline))
    if min(cross(outline[i-1],b,centre) for i,b in enumerate(outline))<.00008:
        # The thin infill at the crown has no room for a second cut.
        shell.extrude(outline,back,front,stone,tint)
        return
    points=[]
    for i,b in enumerate(outline):
        a=outline[i-1]
        length = math.dist(a,b)
        parts = max(1,round(length/.094))
        for t in range(parts):
            u=t/parts
            points.append((a[0]+u*(b[0]-a[0]),a[1]+u*(b[1]-a[1])))
    # A few struck faces and broken corners, clustered at the watercourse,
    # the ends of the top bed and the base of the projecting strings.
    bruises=((-2.32,.196,.056),(-2.06,.45,.078),(-2.368,.68,.053),
             (-1.076,1.282,.05),(-1.49,1.12,.086),(-.32,1.538,.074),
             (1.43,1.112,.084),(1.87,.69,.073),(2.26,.448,.112),
             (2.19,.448,.041),(2.09,.19,.052),(2.48,.199,.07))
    rings = [[] for _ in range(4)]
    tint_rings = [[] for _ in range(4)]
    for i,(u,v) in enumerate(points):
        t = u*mirror*sign
        chip = max(math.exp(-((t-a)/size)**2-((v-b)/.033)**2) for a,b,size in bruises)
        a,b=points[i-1],points[(i+1)%len(points)]
        l,r=math.dist(a,(u,v)),math.dist(b,(u,v))
        nx,ny=(a[1]-v)/l+(v-b[1])/r,(u-a[0])/l+(b[0]-u)/r
        d=max(.0001,math.hypot(nx,ny))
        fx,fy=nx/d,ny/d
        wear=math.sin(68.8*u+53.4*v+age)
        nick=min(.27*min(l,r),.00425+.0017*wear+.012*chip)
        t0=(u,v,back)
        t1=(u,v,front-sign*(.0031+.002*wear+.014*chip))
        t2=(u+fx*nick,v+fy*nick,front-sign*(.0018*chip+.00045*wear))
        t3=(t2[0]*.737+centre[0]*.263,t2[1]*.737+centre[1]*.263,front)
        run = math.exp(-((u+.074*math.sin(v*3.1)-.77)/.085)**2)
        run += .85*math.exp(-((u+1.86+.044*v)/.042)**2)
        wet = max(0.,min(1.,(.349-v)/.335))
        tone=tint*(1.-.168*run-.103*wet-.149*chip)
        geom=(t0,t1,t2,t3)
        delta=(.72,.888,.979,1.024)
        for j,pt in enumerate(geom):
            rings[j].append(pt)
            hue=tone*delta[j]
            tint_rings[j].append((hue*(1.-.061*wet),hue*(1.+.026*wet),hue*(1.-.06*wet)))
    if min(cross(rings[2][i-1],v,centre) for i,v in enumerate(rings[2]))<.0001:
        shell.extrude(outline,back,front,stone,tint)
        return
    sections=[]
    for pts,colors in zip(rings,tint_rings):
        indices=shell.line(pts)
        for i,c in zip(indices,colors):
            shell.col[i]=c
        sections.append(indices)
    for j in range(3):
        shell.stitch(sections[j],sections[j+1],stone,soft=j==2)
    for indices,depth,show in ((sections[0],back,False),(sections[-1],front,True)):
        mid=shell.line([(*centre,depth)],tint)[0]
        for i,a in enumerate(indices):
            shell.face([indices[i-1],a,mid],stone,soft=show)

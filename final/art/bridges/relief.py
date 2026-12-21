"""Stone carving tools in local cap space (+z faces the promenade)."""
import math
from math import sin,cos,pi,tau
from mathutils import Vector
from stonework import Shell,projected,instance


def lerp(a,b,t):
    return a+(b-a)*t


def cubic(a,b,c,d,n=7):
    def at(t):
        u=1-t
        return tuple(u*u*u*x+3*t*u*u*y+3*t*t*u*z+t*t*t*w for x,y,z,w in zip(a,b,c,d))
    return [at(i/n) for i in range(n+1)]


def sweep(s,pts,rad,mat,shade=1.,n=6,flat=1.,phase=0.):
    """Low, half-embedded rolled rib with a parallel transported section."""
    P=[Vector(p) for p in pts]
    if isinstance(rad,(int,float)):rad=[rad]*len(P)
    last=None
    us=[0.]
    rings=[]
    for i,p in enumerate(P):
        ta=(P[min(len(P)-1,i+1)]-P[max(0,i-1)]).normalized()
        if last is None:last=Vector((0,0,1)) if abs(ta.z)<.87 else Vector((0,1,0))
        normal=(last-ta*ta.dot(last)).normalized()
        side=ta.cross(normal).normalized()
        if normal.length<.1:raise ValueError('invalid stone section')
        if i:us.append(us[-1]+(p-P[i-1]).length)
        def point(j):
            a=tau*j/n+phase
            return tuple(p+rad[i]*(side*sin(a)+flat*normal*cos(a)))
        rings.append(s.line([point(j) for j in range(n)],shade))
        last=normal
    for i,(a,b) in enumerate(zip(rings,rings[1:])):
        for j in range(n):
            k=(j+1)%n
            v0=j*tau/n
            v1=(j+1)*tau/n
            s.face([a[j],a[k],b[k],b[j]],mat,[(us[i],v0*rad[i]),(us[i],v1*rad[i]),
                (us[i+1],v1*rad[i+1]),(us[i+1],v0*rad[i+1])],soft=True)
    for a in (rings[0],rings[-1]):s.face(a,mat)


def turned(s,center,rings,mat,n=16,shade=1.,squareness=1.,phase=0.,soft=True):
    """A stack of sections. Each ring is (height, rx, rz[, sway x, sway z])."""
    cx,cy,cz=center
    def p(a):
        return math.copysign(abs(a)**squareness,a)
    lines=[]
    for ring in rings:
        y,rx,rz,*offset=ring
        dx,dz=offset or (0.,0.)
        lines.append([(cx+dx+rx*p(cos(tau*j/n+phase)),cy+y,cz+dz+rz*p(sin(tau*j/n+phase)))
                      for j in range(n)])
    return s.loft(lines,mat,shade,soft=soft)


def orb(s,ctr,r,mat,shade=1.,n=9,m=5):
    a,b,c=r
    profile=[]
    for i in range(m+1):
        t=pi*((i+.156)/(m+.312)-.5)
        profile.append((b*sin(t),a*cos(t),c*cos(t)))
    return turned(s,ctr,profile,mat,n,shade)


def shell_leaf(s,ctr,surface,thickness,material,shade=1.,u=4,v=4):
    """Sculpted four-sided leaves. The surface returns (point, outward vector).
    Each face is a small patch with local distance UV in its two directions.
    """
    rows=[]
    for i in range(v+1):
        alpha=i/v
        p=[surface(alpha,2*j/u-1.) for j in range(u+1)]
        front=[Vector(q)+Vector(ctr) for q,n in p]
        back=[q-Vector(pair[1])*thickness for q,pair in zip(front,p)]
        outline=front+back[::-1]
        row=s.line(outline,shade)
        rows.append(row)
    # A chart per petal. Distances accumulate along the rows and ribs, so
    # every quad continues the grain and no edge samples the very same pits.
    xyz=s.v[rows[0][0]]
    st=[]
    for j,row in enumerate(rows):
        line=[]
        a=sin(2.13*xyz[0]+.347*xyz[1]+1.85*xyz[2])
        for i,k in enumerate(row):
            if i:a+=math.dist(s.v[row[i-1]],s.v[k])
            b=(st[-1][i][1]+math.dist(s.v[rows[j-1][i]],s.v[k]) if j
               else xyz[1]-.341*xyz[0]+.928*xyz[2])
            line.append((a,b))
        st.append(line)
    for k,(a,b) in enumerate(zip(rows,rows[1:])):
        for i in range(len(a)):
            j=(i+1)%len(a)
            ids=[a[i],a[j],b[j],b[i]]
            uv=None
            if i!=u and j!=0:
                uv=[st[k][i],st[k][j],st[k+1][j],st[k+1][i]]
            s.face(ids,material,uv,soft=i<u)
    for row in (rows[0],rows[-1]):
        for j in range(u):
            s.face((row[j],row[j+1],row[-2-j],row[-1-j]),material)


def aliases(obj,col,tag,positions):
    """Leave one WLM prototype at the frame origin and linked layout copies.
    The source is hidden per view layer, with its modifiers live.
    """
    for i,(x,y,z,flipped) in enumerate(positions):
        n=instance(obj,col,tag+' · %02d'%(i+1),(0,0,0))
        if flipped:
            n.rotation_euler.z=pi
            n.location.x*=-1.
            n.location.y*=-1.
        n.location+=projected((x,y,z))
        n['master']=obj['wl_asset']
        del n['wl_asset']
    obj.hide_render=True
    obj.hide_set(True)
    obj['placement']='Linked references in collection 07. Source origin is the socket centre.'


def lotus(B):
    """P09-29. Upper cup and lower hanging petals interlock at the waist."""
    stone,light,cut=B.rail,B.title,B.echo
    stem,carve,veins=Shell(),Shell(),Shell()
    stem.shaft(0,0,[(-.008,.255,.255),(.018,.255,.255),(.036,.212,.212),
                      (.055,.211,.211),(.061,.223,.223),(.075,.249,.249),
                      (.102,.252,.252),(.106,.243,.243)],stone,.995,.006)
    turned(stem,(0,0,0),[(.095,.12,.12),(.12,.119,.119),(.146,.112,.112),
           (.184,.108,.108),(.223,.096,.096),(.236,.092,.092),(.261,.095,.095),
           (.314,.098,.098),(.352,.095,.095),(.379,.091,.091),(.392,.087,.087),
           (.395,.083,.083)],stone,22,.936)
    for i in range(8):
        angle=tau*i/8+pi/8+.017*sin(3.541*i)
        bump=.0029*sin(i*1.997+1.)
        def hang(t,u):
            a=angle+(.396-.043*t)*u+.019*sin(t*pi+i)
            b=cos(a)
            d=sin(a)
            tip=(.1052+bump+.031*abs(u)**1.361-.002*u)
            y=lerp(tip,.232+.003*d,t)
            square=1./max(.61,abs(b),abs(d))
            r=.0945+.0315*(1-t)**2+.0127*sin(pi*t)+.0068*(1-u*u)
            r+=.099*(square-1)*(1-t)**3+.0021*sin(5*u+4*t+i*1.14)
            return (b*r,y,d*r),(b,0,d)
        shell_leaf(carve,(0,0,0),hang,.0165,stone,.987+.041*cos(i*1.772),4,5)
        def facing(t,u):
            a=angle-.082+(.394-.043*t)*u
            b,d=cos(a),sin(a)
            y=lerp(.2295+.0025*sin(a*3.),.389-.036*abs(u)**1.36+bump,t)
            r=.0933-.0035*t+.0114*sin(pi*t)+.0024*(1-u*u)+.0014*sin(u*6.-t)
            return (b*r,y,d*r),(b,0,d)
        shell_leaf(carve,(0,0,0),facing,.0142,cut,.99+.022*cos(4.9*i),4,4)
        def tucked(t,u):
            a=angle+pi/8+(.213-.074*t)*u
            b,d=cos(a),sin(a)
            y=lerp(.108+.016*abs(u),.156,t)
            r=.12-.012*t+.005*(1-u*u)+.10*(1./max(abs(b),abs(d))-1)*(1.-t)**2
            return (b*r,y,d*r),(b,0,d)
        shell_leaf(veins,(0,0,0),tucked,.0123,cut,.91,2,2)
        pts=[]
        for j in range(5):
            a=angle+pi/8-.082+.223*(j/2-1)
            r=.091+.0034*sin(j*.84)
            pts.append((r*cos(a),.380-.022*(1-abs(j/2-1))**.82,r*sin(a)))
        sweep(veins,pts,[.0024,.0029,.0035,.0032,.0023],light,.97,5)
    return stem,carve,veins


def cap_forms(B):
    from carvings import guardian,ripples,square_lotus,fruit,water_dragon
    caps={'yadi':lotus,'yingbo':guardian,'kuahong':ripples,'dongpu':square_lotus,'wangshan':fruit,'suolan':water_dragon}
    shaft,main,incise=caps[B.key](B)
    positions=[(x,B.deck(x)+B.post_y,k*B.zpost,k>0) for k in (-1,1) for x in B.cols_x]
    sources=[]
    for shell,layer,name in ((shaft,'cm','主形'),(main,'cd','起伏'),(incise,'cf','细錾')):
        o=B.put(B.studio,shell,'柱顶 · '+name,layer,pivot=(0,0,0))
        sources.append((o,name))
    from carve_bake import bake
    bake([o for o,name in sources])
    for o,name in sources:
        aliases(o,B.preview,'柱顶 · '+name,positions)

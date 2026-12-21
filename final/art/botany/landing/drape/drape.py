"""The single willow above the eastern abutment. Local coordinates in metres.
The earlier plant supplies the trunk, each main node and the endpoints and
seasonal identities of the terminal shoots. Finer carrier lines are fitted here.
"""
from math import sin,cos,pi
from random import Random
from atelier import V,X,Y,Z,unit,Sheet,ip,smooth
from arbor import Tree
from stock import Stock
import bridges

# Secondary openings. Side, rise and original radius multiplier. The two
# outward-facing branches arch from the socket instead of kinking at the elbow.
ARCHES={
    (0,2):(.043,.138,.824),
    (3,2):(-.036,.091,.862),
    (7,6):(.048,.130,.914),
    (3,7):(-.052,.123,.817),
}
# The original shoulder, carpal fork and crown tip are kept. Spread additional
# buds a little back along their own parent segment. Indexing is zero-based.
SOCKETS=((2,1.),(2,.706),(2,.866),(2,.489),(1,1.),(1,.732),(0,1.),(0,.849),(0,.688))
# The three established levels retain the same terminal identities. The last
# two have matching origins where present. No branch is assigned a new tint.
COUNTS=(9,8,8,7,4)
PENDANTS=(6,6,5,4,2)

def section(a,b,da,db,t):
    """Hermite span, pinning both ends to the parent nodes."""
    u=1.-t
    return a*(u*u*(1.+2.*t))+b*(t*t*(3.-2.*t))+da*(u*u*t)-db*(u*t*t)


def crown_axis(points,lod):
    n=len(points)
    tangents=[unit(points[1]-points[0]+Z*.112)]
    for j in range(1,n-1):
        tangents.append(unit(unit(points[j]-points[j-1])+unit(points[j+1]-points[j])))
    tangents.append(unit(points[-1]-points[-2]-Z*.081))
    runs=[]
    for j,(a,b) in enumerate(zip(points,points[1:])):
        count=((6,4,4),(4,3,3),(3,2,2),(2,2,1),(1,1,1))[lod][j]
        length=(b-a).length
        runs.append([section(a,b,tangents[j]*length,tangents[j+1]*length,k/count)
                     for k in range(count)]+[b])
    return runs


def carrier(base,forward,axis,i,j,lod):
    """A twig arches out from the old axis, relaxes at the crest, then dips."""
    a,m,b=axis
    span=b-base
    flat=unit(V((span.x,span.y,0.)),X)
    side=unit(Z.cross(flat),Y)
    rise=(m-a.lerp(b,.481)).z
    key=35*i+11*j+.316
    bow=min(.146,.19*span.length)*(.564*sin(key)+.33*cos(key*.213))
    arch=min(.69*rise,.294*span.length)
    bow,arch,taper=ARCHES.get((i,j),(bow,arch,.913+.061*cos(key)))
    # A small initial lead from the parent, not a kink in the trailing tip.
    shared=forward*min(.061,.076*span.length)
    def point(t):
        arching=4.*t*(1.-t)
        turn=side*bow*(1.+.28*(t-.5))+arch*Z
        return base+span*t+arching*(turn+shared*(1.-t))
    count=(8,6,4,3,2)[lod]
    points=[point(t/count) for t in range(count)]+[b]
    return points,taper


def wand(fork,k,tip,number,i,j):
    # One continuous twig tips out from each socket. The heavier inner end
    # retains the direction of its support, the finer end yields to gravity.
    height=(.485,.844,1.,.632,.732,.923)[k]
    t=height if height>=1. else height+.031*sin(number*.17)
    start=ip(fork,t)
    local=unit(ip(fork,t+.071)-ip(fork,t-.071))
    v=tip-start
    drop=max(.12,-v.z)
    run=V((v.x,v.y,0.))
    side=unit(Z.cross(run),X)
    gesture=.61*sin(.617*number)+.39*cos(.317*number)
    swell=min(.128,.052*drop+.014)*gesture
    # Retain a small sideways drift near the tip. A constant set of vertical
    # tangents would turn neighboring terminal twigs into parallel cords.
    drift=side*min(.148,.058*drop)*cos(.672*number)
    f=min(.134,.082*drop+.019)
    p=start+run*(.562+.084*gesture)+local*f+Z*(.047-.124*drop)
    q=tip-run*(.061+.038*gesture)+Z*(.433*drop)+drift
    if (i,j,k) in bridges.LEADS:
        lead,fall,along,lift=bridges.LEADS[i,j,k]
        p=start+local*lead-Z*fall
        q=tip-run*along+Z*(lift*drop)+(.496 if (i,j)==(3,2) else .49)*drift
    def at(x):
        u=1.-x
        return (start*(u**3)+p*(3.*x*u*u)+q*(3.*x*x*u)+tip*(x**3)
                +side*(swell*sin(2*pi*x)*sin(pi*x)))
    return at,unit(v.cross(run),unit(Z.cross(local),X)),v.length


class Willow(Tree):
    def __init__(self,lod):
        super().__init__('salix',lod)
        self.arms=Sheet(32)
        self.naked=Sheet(32)
        self.pennants=Sheet(36)
        self.trace=[]

    def bough(self,primary):
        points,radius,end=primary
        runs=crown_axis(points,self.lod)
        path=[x for row in runs for x in row[:-1]]+[points[-1]]
        fractions=[(j+k/(len(row)-1))/3 for j,row in enumerate(runs)
                   for k in range(len(row)-1)]+[1.]
        radii=[end+(radius-end)*(1.-t)**.874 for t in fractions]
        sides=(9,6,4,2,1)[self.lod]
        self.wood.strand(path,radii,sides,self.bark*.941,grain=.68 if sides>5 else 0.)
        return runs

    def bearing(self,runs,axis,i,j):
        slot,u=SOCKETS[j]
        row=runs[slot]
        base=ip(row,u)
        forward=unit(ip(row,min(1.,u+.157))-ip(row,max(0.,u-.157)))
        path,factor=carrier(base,forward,axis,i,j,self.lod)
        n=len(path)-1
        radii=[factor*(.00369+.01431*(1.-k/n)**1.181) for k in range(n+1)]
        sides=(4,3,1,1,1)[self.lod]
        self.arms.strand(path,radii,sides,self.bark*.857)
        return path

    def trailing(self,curve,length,i,j,k,mark,part,exposure):
        lod=self.lod
        # Keep a complete trunk line under a surviving leaf group. Bare
        # secondary twigs gradually give way to their sprays in the distance.
        n=(7 if length<1.2 else 9,5,4,3,2)[lod]
        if (i,j,k) in bridges.LEADS:n+=(4,3,1,0,0)[lod]
        path=[curve(m/n) for m in range(n+1)]
        retained=exposure or k<(6,3,2,1,0)[lod]
        if retained:
            base=(.00221+.00042*cos(mark*.57)+.00039*min(1.,length/2.))
            if k>=3:base*=.834
            base*=(1.,1.08,1.19,1.34,1.54)[lod]
            radii=[.000394+(base-.000394)*(1.-m/n)**1.063 for m in range(n+1)]
            exposed=k==2 and (i,j) in ((3,7),(0,4),(7,6))
            sides=2 if lod==0 and (k==1 or exposed) else 1
            self.naked.strand(path,radii,sides,self.bark*(.86+.044*cos(.714*mark)))
        return path

    def leafy(self,path,across,width,up,tone,part,tile,mark,roll=1.):
        # Separately turned shoulders, with the same basal UV and seasonal
        # identity as the original spray. No view-dependent division.
        layer=self.pennants
        rows=(6,4,2,1,1)[self.lod]
        sway=.347*sin(mark*.422)
        blade=unit(across)
        # Keep adjacent rows from crossing on a very short arched twig.
        chord=path[-1]-path[0]
        flexibility=roll*smooth(.97,1.84,chord.length/width)
        heading=unit(chord)
        for j in range(rows+1):
            t=j/rows
            center=ip(path,t)
            ray=unit(ip(path,t+.074)-ip(path,t-.074))
            ray=unit(heading.lerp(ray,flexibility))
            blade=unit(blade-ray*blade.dot(ray),ray.orthogonal())
            z=unit(blade.cross(ray))
            if not j and z.dot(up)<0:blade=-blade;z=-z
            angle=.512*sin(mark*.366)+flexibility*(t*sway+.287*sin(t*pi))
            right=blade*cos(angle)+z*sin(angle)
            normal=z*cos(angle)-blade*sin(angle)
            # Vary the roll smoothly down the twig without moving the socket.
            w=width*(.772-.17*t+.312*sin(pi*t) if rows>1 else .943)
            for edge in (0,1):
                lateral=edge-.5
                pos=center+right*(lateral*w)
                uv=(1.+(tile%4+.009+.982*edge)*.25,(tile//4+.006+.987*t)*.25)
                n=unit(normal*.763+up*1.74+right*(lateral*.48)+ray*(.383*(t-.46)))
                last=layer.v(pos,tone,uv,part,n)
            if j:layer.face(last-3,last-2,last,last-1)

    def blades(self,path,tint,seed):
        # Match Tree.simple_leaves' random sequence. The late-season drops
        # keep exactly the original selection and tint rather than adding leaves.
        rng=Random(seed)
        layer=self.leaves
        for j in range(5):
            f=.272+.061*j
            axis=unit(ip(path,f+.048)-ip(path,f-.048))
            edge=unit(axis.cross(Z),X)*(1 if j%2 else -1)
            d=unit(axis*rng.uniform(.36,1.17)+edge+Z*rng.uniform(-.71,.58))
            length=.078*rng.uniform(.681,1.23)
            half=length*rng.uniform(.171,.273)*.302
            normal=unit(Z+.261*axis+rng.uniform(-.41,.283)*edge)
            side=unit(normal.cross(d),Y)
            face=unit(d.cross(side))
            part=rng.random()
            dye=tint*rng.uniform(.771,1.213)
            twist=rng.uniform(-.29,.274)
            for m,t in enumerate((0.,.213,.481,.751,1.)):
                width=half*(.052+.948*sin(pi*t)**.854)*(1.18-.362*t)
                p=ip(path,f)+d*(length*t)+face*(half*(.43*sin(pi*t)-.7*t*t))+side*half*twist*t
                for u in (-1.,1.):
                    q=p+side*width*u+face*(twist*width*t*u)
                    n=unit(face+side*(.256*u-twist*t)+d*((t-.5)*.63))
                    a=layer.v(q,dye*(.817+.154*t+.031*u),(t,.5+.5*u),part,n)
                if m:layer.face(a-3,a-1,a,a-2)

    def compose(self,stock,study=None):
        self.trunk(*stock.base)
        lod=self.lod
        for i,(primary,branches) in enumerate(stock.boughs):
            if study and i!=study[0]:continue
            runs=self.bough(primary)
            for j,(axis,roof,drops,blade) in enumerate(branches[:COUNTS[lod]]):
                if study and j!=study[1]:continue
                fork=self.bearing(runs,axis,i,j)
                tile,start,v,width,up,tone,part,across=roof[0]
                if (i,j) in bridges.CROWNS:
                    bridges.ceiling(fork,(i,j),v,width,up,tone,part,317*i+19*j,self.leafy)
                else:
                    self.cluster(tile if lod<3 else 8,'sway' if lod<3 else 'flat',
                                 fork[0],v,width,up,tone,part,across)
                for k,spray in enumerate(drops[:PENDANTS[lod]]):
                    tile,start,v,width,up,tone,part,_=spray
                    tip=start+v
                    number=317*i+19*j+k
                    curve,side,length=wand(fork,k,tip,number,i,j)
                    exposure=(part+.779*.5085780621)%1.<.027
                    path=self.trailing(curve,length,i,j,k,number,part,exposure)
                    scale=(1.,1.,1.037,1.171,1.641)[lod]
                    if (i,j,k) in bridges.FOLLOW:
                        bridges.fallen(path,(i,j,k),side,width*scale,up,tone,part,number,self.leafy)
                    else:
                        # The broad summer shoulder of the lowest elbow
                        # would double back if it followed the entire local turn.
                        roll=.373 if (i,j,k)==(3,7,2) else 1.
                        self.leafy(path,side,width*scale,up,tone,part,tile,number,roll)
                    if not lod and k<2:self.blades(path,*blade[k][1:])
                    self.trace.append((i,j,k,part,tuple(fork[0]),tuple(path[0]),tuple(path[-1])))

    def finish(self,root,key,materials):
        ob=super().finish(root,key,materials)
        self.arms.finish('侧枝 · '+key,root,key,materials)
        self.naked.finish('下垂枝 · '+key,root,key,materials)
        self.pennants.finish('柳梢叶簇 · '+key,root,key,materials)
        return ob

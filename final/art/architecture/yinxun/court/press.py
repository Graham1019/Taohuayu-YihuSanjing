"""Press the fine east-row clay once both lower hips have been fitted.
Retain the 45 M castings, seat the F moulds and subdivide planar D faces last.
Run in Blender from the repository root with a new destination directory.
"""
from pathlib import Path
from math import atan2,cos,sin,pi,tau
from random import Random
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ART=Path('final/art/architecture').resolve()
sys.path[:0]=[str(HERE),str(ART/'yinxun'),str(ART)]
import bpy
from fitting import X,Y,Z,V,Stock,dist,pieces
from east_tiles import PITCH,CLAY,LIP,TONGUE
from stamp import reset_browser_directory
from panel_samples import front
AXIS=(X+.032*Z).normalized()
UP=AXIS.cross(Y)
PREFIX=('东南翼 · 下檐 · ','东次间 · 下檐 · ','东北翼 · 下檐 · ')
CASING=('东南翼 · 下檐 · 瓦当 · M','东次间 · 下檐 · 瓦当 · M','下檐 · 东瓦 · M')
LANES=(range(-22,-13),range(-13,14),range(14,23))
BYNAME={m.name:m for m in CLAY}

class Seat:
    """Work directly off the bearing ring and front material plane."""
    def __init__(self,ob,p):
        verts=[ob.matrix_world@q.co for q in p.points]
        self.front=sum(verts[-24:],V())/24
        ring=verts[24:48]
        self.i=round(self.front.y/PITCH)
        self.c=sum(ring,V())/24-AXIS*.014
        v=ring[0]-self.c-AXIS*.014
        self.r=v.length
        self.angle=atan2(v.dot(UP),v.dot(Y))
        self.mat=BYNAME[ob.data.materials[p.faces[-1].material_index].name]
        self.u=(verts[-23]-verts[-24]).normalized()
        self.v=AXIS.cross(self.u)
        uv=ob.data.uv_layers.active.data[p.faces[-1].loop_start].uv
        self.ofs=tuple(uv)
        self.p0=verts[-24]
        if (self.front-self.c-AXIS*.024).length>.000003 or abs(self.c.y-PITCH*self.i)>.000003:
            raise ValueError('Changed seal axis')
    def chart(self,v):
        p=v-self.p0
        return (self.ofs[0]+p.dot(self.u),self.ofs[1]+p.dot(self.v))

def skin(stock,rows,tints,mat,plane=None,st=None,pole=False):
    """Join ordered loops from the outer foot in towards the central crown."""
    n=len(rows[0])
    for j,row in enumerate(rows):
        ids=stock.ring(row)
        for v,brightness in zip(ids,tints[j]):
            stock.tints[v]=(brightness,brightness,brightness)
        if j:
            for k in range(n):
                l=(k+1)%n
                face=(prev[k],prev[l],ids[0]) if pole and len(ids)==1 else (prev[k],prev[l],ids[l],ids[k])
                if plane:uv=[plane(stock.vertices[v]) for v in face]
                else:uv=(st[j-1][k],st[j-1][k+1],st[j][k+1],st[j][k])
                stock.face(face,uv,mat,True)
        prev=ids

def bevel(stock,s,rng):
    # Lip shoulders bed into the original two conical returns. Keep
    # the light line wider over the upper crown and softly rolled under.
    n=52 if -8<=s.i<=4 else (36 if -18<=s.i<=17 else 32)
    if s.i==-1:n=60
    phase=rng.uniform(-pi,pi)
    heel=rng.uniform(-.19,.19)
    fire=rng.uniform(-.027,.024)
    reach=rng.uniform(-.18,.22)
    # profile = projection in mm, fraction of old outer radius, tone.
    profile=((19.7,.943,.775),(23.22,.932,.819),(26.47,.888,.879),
             (28.16,.843,.909),(27.27,.792,.881),(25.53,.766,.811),(23.18,.744,.759))
    rows=[[] for x in profile]
    paint=[[] for x in profile]
    for k in range(n):
        a=s.angle+tau*k/n
        radial=Y*cos(a)+UP*sin(a)
        # Independent, low frequency slip from compression and firing.
        uneven=.18*sin(3*a+phase)+.09*cos(5*a-.46*phase)
        height=.18*cos(2*a+phase)+.13*sin(4*a-1.6*phase)+reach
        light=fire+.019*cos(2*a+phase*.72)+.025*sin(a)
        for j,(u,r,q) in enumerate(profile):
            w=(1.-abs(j-3)/3.)
            point=s.c+AXIS*(.001*(u+height*w))+radial*(s.r*r+.001*(uneven+heel*(j-3.)/3.))
            rows[j].append(point)
            paint[j].append(q+light*(.82+.18*w))
    # U integrates the length of each returning shoulder. Across the
    # lip V follows the same angular scale through every profile row.
    uv=[[] for row in rows]
    t0=rng.uniform(-.84,.88);t1=rng.uniform(-.64,.77)
    for k in range(n+1):
        arc=list(dist([row[k%n] for row in rows]))
        for j,u in enumerate(arc):uv[j].append((u+t0,t1+s.r*.844*tau*k/n))
    skin(stock,rows,paint,LIP,st=uv)

# On a few impressions one side of the clay did not fill the mould.
# The worn template still has the same eight petal axes and a full lip.
# Deboss in the local axial direction only, without altering the roots,
# centreline, chart, pigments or the neighbours. Values are inferred.
PRESS={-20:(-.65,.28),-16:(2.71,.43),-11:(-1.60,.25),
       -8:(.67,.49),-5:(-2.14,.35),-2:(1.27,.21),
       2:(2.31,.46),4:(-.99,.27),9:(-.26,.31),15:(1.32,.41),20:(-2.74,.26)}

def flower(stock,s,rng):
    bearing,loss=PRESS.get(s.i,(0.,0.))
    angle=s.angle+rng.uniform(-.117,.117)
    slip=rng.uniform(-.037,.041)
    push=rng.uniform(.922,1.046)
    span=rng.uniform(.965,1.022)
    for k in range(8):
        a=angle+tau*k/8.+rng.uniform(-.015,.015)
        along=Y*cos(a)+UP*sin(a)
        side=AXIS.cross(along)
        size=span*rng.uniform(.977,1.016)
        height=push*rng.uniform(.0039,.00448)
        width=rng.uniform(.0092,.01004)
        skew=rng.uniform(-.0012,.0012)
        fire=slip+rng.uniform(-.012,.016)
        compression=loss*(.24+.76*(.5+.5*cos(a-bearing))**2)
        rows=[];paint=[]
        for q,crest,n,tone in ((1.,-.00042,12,.912),(.65,.537*height,12,1.052),(0.,height,1,1.087)):
            row=[];wash=[]
            for j in range(n):
                t=tau*j/n
                u=q*cos(t)
                v=q*sin(t)
                # Slightly fuller towards the tip, with room between
                # adjacent petals even when the mould was not level.
                x=size*(.0294+.0197*u)
                y=width*v*(1.+.27*u)+skew*(1.-q)*.83
                y=max(-.353*x,min(.353*x,y))
                h=crest+.00028*v*u+.00011*v
                h-=max(h,0.)*compression*(1.+.095*u)
                row.append(s.front+along*x+side*y+AXIS*h)
                wash.append(tone+fire+.022*u+.012*v)
            rows.append(row);paint.append(wash)
        skin(stock,rows,paint,s.mat,plane=s.chart,pole=True)
    rows=[];paint=[]
    for radius,height,light in ((.0129,-.00054,.894),(.0081,.00282,1.039),
                                 (.0043,.00418,1.101),(0.,.00462,1.11)):
        row=[];wash=[]
        n=16 if radius else 1
        for i in range(n):
            a=angle+tau*i/n
            h=height*push
            h-=max(h,0.)*loss*(.34+.13*cos(a-bearing)*radius/.0129)
            row.append(s.front+AXIS*h+(Y*cos(a)+UP*sin(a))*radius)
            wash.append(light+slip+.009*sin(a))
        rows.append(row);paint.append(wash)
    skin(stock,rows,paint,s.mat,plane=s.chart,pole=True)

def replace_mesh(ob,stock):
    result=stock.build(ob.name+' · 暂存',None,ob.users_collection[0],base=ob.location,angle=88.)
    old=ob.data
    label=old.name
    ob.data=result.data
    bpy.data.objects.remove(result,do_unlink=True)
    if not old.users:bpy.data.meshes.remove(old)
    ob.data.name=label
    ob.data.update()

def stamp(prefix,source,lanes):
    mould=bpy.data.objects[source]
    seats=[Seat(mould,p) for p in pieces(mould) if len(p.points)==96]
    if [s.i for s in seats]!=list(lanes):raise ValueError('Lost course order')
    edge=bpy.data.objects[prefix+'勾头收口 · F']
    if len(edge.data.vertices)!=204*len(seats):raise ValueError('Unexpected source rim')
    stock=Stock()
    for seat in seats:
        rng=Random(349129+8939*seat.i)
        bevel(stock,seat,rng)
        flower(stock,seat,rng)
    replace_mesh(edge,stock)

def guide(control):
    """Round the shoulders between successive mid-points of the template."""
    yield control[0]
    for a,b,c in zip(control,control[1:],control[2:]):
        yield (a+b)*.5
        yield (a+6*b+c)*.125
    yield (control[-2]+control[-1])*.5
    yield control[-1]

def bead(stock,p,ob):
    # Read the throat from the existing pressed plate. Use the central
    # low point on the front rim, in the original YZ plane.
    front=[ob.matrix_world@q.co for q in p.points[13:]]
    bottom=min(front,key=lambda q:q.z)
    base=bottom+.082*Z
    i=round(base.y/PITCH-.5)
    if abs(base.y-(i+.5)*PITCH)>.000003:raise ValueError('Changed plate pitch')
    # Positive offsets are to the north. The running bead is bedded
    # slightly inside the lower edge and tapers into the pointed end.
    right=[(0.,-72.1),(6.45,-61.95),(15.3,-47.6),(32.,-41.4),(55.,-30.1),(70.2,-6.6),(74.3,8.8)]
    path=[(-y,z) for y,z in right[1:][::-1]]+right
    line=list(guide([base+.001*(Y*y+Z*z) for y,z in path]))
    rng=Random(512975+11029*i)
    t0,t1,fire=rng.uniform(-.9,.8),rng.uniform(-.76,.8),rng.uniform(-.041,.022)
    press=rng.uniform(.89,1.05)
    rows=[];colours=[];uv=[]
    for j,point in enumerate(line):
        f=abs(point.y-base.y)/.0743
        normal=X.cross(line[min(j+1,len(line)-1)]-line[max(0,j-1)]).normalized()
        # Even at the crest of the point, keep the two shoulders apart.
        w=.00196+.00236*min(1.,2.4*f)
        q=press*(.56+.44*min(1.,3.*f))*min(1.,(len(line)-1-j)*.53,j*.53)
        profile=((w,-.00043,.90),(.56*w,.00196*q-.00043,.984),
                 (0.,.00289*q-.00043,1.004),(-.56*w,.00196*q-.00043,.965),(-w,-.00043,.862))
        row=[point+normal*d+X*depth for d,depth,a in profile]
        rows.append(row)
        colours.extend(a+fire-.051*(1.-f) for d,depth,a in profile)
        st=list(dist(row))
        uv.append([(t0+point.y-normal.y*(v-st[2]),t1+point.z-normal.z*(v-st[2])) for v in st])
    first=len(stock.vertices)
    stock.patch(rows,TONGUE,soft=True,uv=uv)
    for k,v in enumerate(colours):stock.tints[first+k]=(v,v,v)

def dress_edge(prefix):
    plate=bpy.data.objects[prefix+'滴水 · D']
    old=bpy.data.objects[prefix+'滴水下沿 · F']
    stock=Stock()
    moulds=list(pieces(plate))
    if len(old.data.vertices)!=44*len(moulds):raise ValueError('Changed rim')
    for p in moulds:
        if len(p.points)!=26:raise ValueError('Changed original drip')
        bead(stock,p,plate)
    replace_mesh(old,stock)

def main(dirname):
    src=Path(bpy.data.filepath)
    out=Path(dirname)/src.name
    if out.exists():raise FileExistsError(out)
    if src.name!='QuyuanPavilion.blend' or any(k+'筒瓦 · D' not in bpy.data.objects for k in PREFIX):
        raise ValueError('Expected a complete lower eave with both hips')
    for prefix,source,lanes in zip(PREFIX,CASING,LANES):stamp(prefix,source,lanes)
    for prefix in PREFIX:dress_edge(prefix)
    # Read the 26 original points of each drip before refining the bearing.
    for prefix in PREFIX:front(bpy.data.objects[prefix+'滴水 · D'])
    bpy.context.view_layer.update()
    out.parent.mkdir(exist_ok=True,parents=True)
    reset_browser_directory()
    # Keep the inherited render output local to the document.
    for scene in bpy.data.scenes:
        if not scene.render.filepath.startswith('//'):scene.render.filepath='//preview/'
    bpy.context.preferences.filepaths.save_version=0
    if any(v.startswith('/') and not v.startswith('//') for v in bpy.utils.blend_paths(absolute=False)):
        raise ValueError('Unresolved nonportable path')
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True,relative_remap=False)

if __name__=='__main__':main(sys.argv[sys.argv.index('--')+1])

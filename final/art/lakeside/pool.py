"""Five Red Carp Pool quays. Surface heights and collision footprints are survey inputs."""
from pathlib import Path
import sys, math
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *

# Engine east, south, local east, local south, span, depth, floor.
Surfaces=[(-871.37,1351.6,.986,-.166,8.97,9.814,1.04),
          (-873.16,1341.24,.99,-.14,10.16,11.738,1.066),
          (-864.692,1357.956,.961,-.275,7.72,10.91,1.104),
          (-864.676,1366.465,.986,-.166,5.204,7.277,1.096),
          (-863.421,1372.301,.982,-.188,6.447,7.017,1.121)]
O=Surfaces[0][:2]
joint=coat('背衬 | haunch',0x464842,4,322)
base=coat('灰浆 | mortar',0x615e57,4,321)
moss=coat('石绿 | tide',0x52613b,15,320)
ink=coat('泄水 | liner',0x322e27,4,323)
iron=coat('湿铁锈 | spout',0x635345,9,326)
steps=[coat('砌石 · '+str(i),c,4,60) for i,c in enumerate([0x69675d,0x62655d,0x655f59,0x736e61,0x6f706c,0x72675c,0x5c645d])]
coping=[coat('压顶 · '+str(i),c,4,324) for i,c in enumerate([0xab9f8b,0xb4ac98,0xb6aea5,0xb1a795])]
paths=[coat('青石 · '+str(i),c,3,325) for i,c in enumerate([0x928e84,0x9f9b8f,0xa49b8c,0x908e88,0x988f85])]

def ashlar(stock,rng,p,u,w,d,h,material,edge=.009,wear=0,runoff=False):
    # Each course is bedded slightly back from the one above. Leave real
    # joints; the jagged point on one arris alternates with an eased corner.
    v=Z.cross(u)
    cuts=[rng.uniform(.65,1.46)*edge for _ in range(4)]
    cuts[rng.randrange(4)]+=rng.random()**2*wear
    origin=V((rng.uniform(-3,3),rng.uniform(-3,3),0))
    rings=[]
    for t,(height,bevel) in enumerate(((-.5*h,edge),(-.5*h+edge,0),(.5*h-edge,0),(.5*h,edge))):
        points=[]
        x=w*.5-bevel;y=d*.5-bevel
        for j,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
            s=cuts[j]*(1-.48*(bevel/edge))*(1+.21*sin(.81*t+j))
            s=min(s,.42*min(w,d))
            pa=u*(x*sx)+v*((y-s)*sy)
            pb=u*((x-s)*sx)+v*(y*sy)
            if sx*sy<0:pa,pb=pb,pa
            for pt in (pa,pb):
                points.append(p+pt+Z*height)
        ids=stock.ring(points);rings.append(ids)
        for j,q in zip(ids,points):
            darkness=.93+.063*float(t>=2)+.037*sin(9*q.x+3*q.y)
            if t==0:darkness*=.775
            stain=.0
            if runoff:stain=max(0,1-abs(q.z-.123)*2.15)*(.15+.18*sin(q.y*13.6+q.x*7.9+.34)**2)
            stock.tints[j]=(darkness-stain,darkness-.7*stain,darkness-.9*stain)
    for j,ring in enumerate(rings):
        if j in (0,3):
            cap=ring[::-1] if j==0 else ring
            stock.face(cap,[((stock.vertices[a]+origin).dot(u),(stock.vertices[a]+origin).dot(v)) for a in cap],material)
        if j==0:continue
        length=origin.x
        for k in range(8):
            m=(k+1)%8
            delta=(stock.vertices[ring[m]]-stock.vertices[ring[k]]).length
            ids=(rings[j-1][k],rings[j-1][m],ring[m],ring[k])
            stock.face(ids,[(length+(delta if j0 in (1,2) else 0),stock.vertices[idx].z+origin.y) for j0,idx in enumerate(ids)],material)
            length+=delta

def split(span,step,rng):
    # Centre-to-centre rhythm changes at every corner, without short offcuts.
    n=max(round(span/step),1)
    weights=[rng.uniform(.71,1.28) for _ in range(n)]
    a=-span*.5
    for weight in weights:
        length=weight*span/sum(weights)
        yield a+length*.5,length
        a+=length

def drain(s,c,u,rng):
    # A small open-ended slot with daylight on the outer lip. Its interior
    # leads to the inset masonry core, never to a hole through the walk.
    normal=u.cross(Z)
    for sx in (-1,1):
        ashlar(s,rng,c+u*.089*sx,u,.059,.164,.117,steps[1],.004)
    for t in (-1,1):
        ashlar(s,rng,c+Z*(t*.046),u,.12,.164,.025,steps[3],.003)
    s.spin([(.032,0),(.036,.006),(.036,.148),(.038,.154),(.037,.158),
            (.03,.161),(.027,.157),(.027,.004)],iron,18,origin=c-normal*.062,
           axis=normal,u=u,cyclic=True)
    s.spin([(.031,-.065),(.031,.018)],ink,16,origin=c,axis=normal,u=u,cap=1)

def landing(index,data):
    ex,so,a,b,w,d,y=data
    u=V((a,-b,0)).normalized();v=Z.cross(u)
    p=V((ex-O[0],O[1]-so,0))
    col=group('%02d · '%(10+index)+['观鱼台','北廊','水阁','小院','南亭'][index])
    origin=datum('台基 · '+str(index),col,p+Z*y,.31)
    origin['fixed_footprint_m']=[w,d]
    origin['up_vector']=[0.,0.,1.]
    rng=random.Random(2806+7*index)
    structure,trim,litter=Clay(),Clay(),Clay()
    def run(mesh,name,key):
        ob=mesh.make(name,'lakeside/pool-'+key,col,base=p+Z*y)
        ob['surface_id']=index
    # A complete backing persists behind every reveal, joint and missing chip.
    def core(c,w,d,z,h,mat):
        structure.beam(c-u*(w/2)+Z*z,c+u*(w/2)+Z*z,d,h,mat,across=v)
    core(p,w-.258,d-.258,(y-.211-.385)*.5,y-.211+.385,joint)
    core(p,w-.034,d-.034,y-.158,.174,base)
    core(p,w-.481,d-.481,y-.068,.112,base)
    for i in range(4):
        along=[u,v,-u,-v][i]
        out=along.cross(Z)
        half=(w if i%2 else d)*.5
        length=d if i%2 else w
        rim=p+out*half
        # Three staggered courses, retreating below the cap. The number of
        # water-worn arrises follows the visible face and does not tile.
        pos=-.284
        for j,high in enumerate([.221,.518,y-.139]):
            middle=.5*(pos+high)
            height=high-pos
            span=length-(.336 if i%2 else .036)
            for n,(a1,s) in enumerate(split(span,1.36+.28*(j%2),rng)):
                inner=.092+rng.uniform(-.019,.022)+(.017 if j==0 else 0)
                q=rim+along*a1-out*inner+Z*(middle+rng.uniform(-.002,.002))
                width=s-.011
                mat=rng.choice(steps)
                if j==2 and i in (0,3) and n==1:
                    # Actual four-sided channel masonry and a hollow sleeve.
                    h=.12
                    for side in [-1,1]:
                        ashlar(trim,rng,q+along*(side*(width*.25+h*.5)),along,width*.5-h,
                               .153,height-.011,mat,.008,.021,True)
                    for side in [-1,1]:
                        ashlar(trim,rng,q+Z*(side*(height+.117)*.25),along,h*2,
                               .15,(height-.117)*.5-.008,mat,.007,.008,True)
                    drain(trim,q,along,rng)
                else:
                    ashlar(trim,rng,q,along,width,.154,height-.012,mat,.009,.036,True)
                if not j:
                    for segment in range(rng.choice([1,2,4,5])):
                        t=along*rng.uniform(-.39,.39)*s
                        h=.04+.105*rng.random()
                        r0=q+t+out*.076
                        r0.z=h
                        rad=rng.uniform(.039,.162)
                        path=[r0+along*(k*.5*rad)+Z*(.011*sin(k*1.3+i+q.x)) for k in (-2,-1,0,1,2)]
                        litter.twig(path,[.001,.006,.012,.008,.001],moss,count=6)
            pos=high
        # Separate press stones. Conceal the sub-cap joint beneath each
        # pot foot; keep a narrow bevel to catch reflected sky.
        span=length-(.43 if i%2 else -.076)
        for a1,s in split(span,1.244,rng):
            q=rim+along*a1-out*.093+Z*(y-.07)
            ashlar(structure,rng,q,along,s-.007,.267,.14,rng.choice(coping),.009,.011)
    nx=round((d-.465)/.71);step=(d-.465)/nx
    for j in range(nx):
        along=(j+.5-nx*.5)*step
        for x,span in split(w-.465,1.24 if j%3 else 1.47,rng):
            q=p+u*x+v*along+Z*(y-.0295+rng.uniform(-.0009,.0009))
            ashlar(trim,rng,q,u,span-.007,step-.006,.059,rng.choice(paths),.0038,.008)
    run(structure,'01 压顶与背衬','s')
    run(trim,'02 错缝石与泄水口','m')
    run(litter,'03 水线苔舌','d')

def build(folder):
    scene=new_file('花港 · 红鱼池五座台基')
    scene['ref']='T06 · live geometry, drained edges locally inferred'
    scene['east_south_m']=list(O)
    for i,site in enumerate(Surfaces):landing(i,site)
    save_file(folder/'CarpPool.blend',(-14,-13,6),(3,0,.56),36.)
if __name__=='__main__':build(workspace())

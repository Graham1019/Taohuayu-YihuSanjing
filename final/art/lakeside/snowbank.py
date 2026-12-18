"""North shore. Profiles in (south,up) relative to the surveyed rest level.
T04 is a winter composition, not a drawing of the concealed bench fasteners.
The same stock sits on the traversable 5 m samples on all days of the year."""
from pathlib import Path
import sys,csv
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
from woodshop import IRON
IRON=coat("公园椅 · 铸铁",0x393738,9,221,.62)
RUST=coat("锈边 · 铸铁",0x614437,9,221,.71)
PIN=coat("压铆 · 青铜",0x927155,9,221,.37)
RAIL=coat("扶手 · 红漆",0x8b3c30,6,221,.5)
WOOD=tuple(coat(f"红褐木 · {i+1}",x,5,221,.52) for i,x in enumerate((0x723525,0x7f3b29,0x793627,0x773324)))
SNOW=Finish("椅面积雪 · 双姿态",0xf2f7ff,26,.92,337)
CHIP=coat("磨边 · 木芯",0x99643f,5,221,.67)
PAN=[(-.174,.398),(-.093,.392),(-.009,.394),(.076,.402),(.159,.416),(.234,.419),(.256,.387)]
BACK=[(-.184,.413),(-.186,.506),(-.199,.596),(-.219,.686),(-.253,.771)]
ARM=[(-.207,.588),(-.135,.616),(-.03,.641),(.051,.645),(.116,.634),(.169,.611),(.189,.585)]
EDGE=.759
def pt(x,s,h):return V((x,-s,h))
def catmull(points,n):
    v=list(map(V,points))
    res=[]
    for i in range(len(v)-1):
        a,b,c,d=v[max(0,i-1)],v[i],v[i+1],v[min(i+2,len(v)-1)]
        for j in range(n):
            t=j/n
            res.append(b+.5*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(-a+3*b-3*c+d))))
    return res+[v[-1]]

def cast(c,x,path,rx,r,paint,sides=12,sub=3):
    samples=catmull([pt(x,*q) for q in path],sub)
    rings=[];lengths=[0.]
    for i,v in enumerate(samples):
        tangent=(samples[min(i+1,len(samples)-1)]-samples[max(0,i-1)]).normalized()
        normal=tangent.cross(X)
        row=[]
        for j in range(sides):
            a=tau*j/sides
            row.append(v+X*(rx*cos(a))+normal*(r*sin(a)))
        rings.append(row)
        if i:lengths.append(lengths[-1]+(v-samples[i-1]).length)
    c.sweep(rings,paint,lengths=lengths,soft=True)
    return samples

def chair(p,col):
    m=Clay();d=Clay()
    for section,thick in [(PAN,.034),(BACK,.029)]:
        for i,(a,b) in enumerate(zip(section,section[1:])):
            u=pt(0,*a);v=pt(0,*b);across=(v-u).normalized()
            q=(u+v)*.5;w=(v-u).length-(.0014 if section==PAN and i==5 else .0054)
            m.beam(q-X*.832,q+X*.832,w,thick,WOOD[(i+(section==PAN))%4],edge=.0055,across=across,tex=(.377*i,.419*i))
            # Local up for the pan and out towards the lake for the back.
            outward=across.cross(X)
            if section==BACK:outward=-outward
            for sign in (-1,1):
                centre=q+X*EDGE*sign
                d.spin([(.009,thick*.5-.002),(.011,thick*.5+.0004),(.009,thick*.5+.002),(.005,thick*.5+.003)],
                       PIN,10,origin=centre,axis=outward)
                d.spin([(.008,-thick*.5-.006),(.009,-thick*.5+.004)],IRON,8,origin=centre,axis=outward)
    for sign in (-1,1):
        x=sign*EDGE
        cast(m,x,[(-.282,.752),(-.25,.689),(-.224,.594),(-.214,.503),(-.212,.398),
             (-.198,.366),(-.166,.352),(-.089,.347),(.006,.351),(.147,.372),(.232,.378)],.029,.024,IRON)
        for e in [-1,1]:
            cast(m,x,[(e*.219,.015),(e*.211,.102),(e*.192,.207),(e*.162,.293),(e*.124,.356)],.028,.026,IRON)
            m.spin([(.042,-.005),(.043,.009),(.042,.015),(.033,.028),(.023,.036)],IRON,14,origin=pt(x,e*.219,0))
            cast(d,x,[(e*.177,.25),(e*.139,.272),(e*.105,.295),(e*.086,.291),
                (e*.08,.277),(e*.091,.269),(e*.103,.274)],.011,.0074,IRON,9,3)
            d.spin([(.015,.017),(.017,.029),(.014,.033),(.007,.036)],PIN,10,origin=pt(x,.143*e,.328),axis=X*sign,u=Y)
            for a in (-1,1):
                d.spin([(.0054,.011),(.006,.016),(.0054,.018)],RUST,6,origin=pt(x+.032*a,e*.219,0),soft=False)
        cast(m,x,[(-.224,.562),(-.128,.603),(-.023,.626),(.08,.629),(.149,.609),
                  (.181,.583),(.188,.552),(.175,.523),(.15,.508),(.131,.513)],.021,.017,IRON)
        cast(m,x,ARM,.037,.023,RAIL,16,4)
        # Hand-worn outer arris and tiny interruptions in the mahogany wash.
        rng=random.Random(810+sign)
        for j in range(9):
            z=rng.choice([0,1,2,3]);a,b=BACK[z],BACK[z+1]
            q=pt(sign*rng.uniform(.585,.819),.5*(a[0]+b[0])+.014,.5*(a[1]+b[1])+.025*rng.uniform(-1,1))
            d.bead(q,(rng.uniform(.004,.014),.0016,.00087),CHIP,7,4)
    d.pipe(pt(-EDGE,.038,.346),pt(EDGE,.038,.346),.014,IRON,count=12)
    m.make('10 · 十条木板与弧形椅架','lakeside/beishan-m',col,parent=p,angle=38)
    d.make('11 · 防松钉帽、撑杆与铁花','lakeside/beishan-d',col,parent=p,angle=39)

# Soft brush dabs on the windward and wind-shadow sides. Gaussians have
# individual centre, along/across radii and throw. Keep the surface editable.
brush=[(-.72,-.14,.08,.061,.013),(-.551,-.082,.09,.057,.008),
       (.189,-.049,.065,.068,-.016),(.401,.109,.13,.069,.008),
       (-.318,.146,.102,.035,-.009),(.707,.173,.056,.048,.01),
       (.256,-.168,.025,.038,.006),(-.118,-.132,.075,.059,.011)]
def cap(p,col,name,axis,centre,length,width,depth,rest,segments,n,seed):
    c=Clay();rng=random.Random(seed)
    axis=V(axis).normalized()
    sideways=Z.cross(axis)
    rings=[];targets=[]
    rough=depth*.038
    back=name.startswith("21 ·")
    for i in range(segments+1):
        x=(2*i/segments-1)*length
        hem=.34+.66*sqrt(max(0.,min(1.,(length-abs(x))/(depth*.72))))
        row=[]
        for j in range(n):
            t=j*tau/n;u=cos(t);v=sin(t)
            w=width*u*hem*(1+.013*sin(83*x+2*u+seed)+.023*cos(31*x+seed))
            h=rest(x,w)
            lift=(1. if v>0 else -.26)*pow(abs(v),.615)*hem*depth
            drag=sum(hh*exp(-((x-a)/r)**2-((w-b)/d)**2) for a,b,r,d,hh in brush)
            arc=lift*(1.+.037*cos(9*w+23*x)+.036*sin(38*w-4*x))
            if v>0:
                arc+=v*(drag*depth/.088+rng.uniform(-rough,rough))
            row.append(centre+x*axis+w*sideways+Z*(h+arc))
            if back:
                # The slab behind the shoulder is 29 mm thick and leans 0.4 m
                # per metre. Collapse under its top edge, inside the timber.
                end=h-.011+arc*.062
                across=.219+.40*(end-.686-.016)+.092*w
                targets.append(axis*(.961*x)+sideways*across+Z*end)
            else:
                targets.append(centre+axis*(.961*x)+sideways*(.733*w)+Z*(h-.011+arc*.062))
        rings.append(row)
    c.sweep(rings,SNOW,soft=True,lengths=[i*length*2/segments for i in range(segments+1)])
    ob=c.make(name,'lakeside/beishan-d',col,parent=p,angle=69)
    ob.shape_key_add(name='Snow · 满积雪',from_mix=False)
    key=ob.shape_key_add(name='Thaw · 回落',from_mix=False)
    for q,v in zip(key.data,targets):q.co=v
    key.value=0.
    ob['wl_thaw']=key.name
    ob['note']='导出时保持回落为 0。位置偏移由导出器从两个姿态求差，运行时由雪量驱动。'
    smooth=ob.modifiers.new('圆润外缘 | Subdivision','SUBSURF')
    smooth.levels=1;smooth.render_levels=1
    # Protect the underside for local edits with Blender's Sculpt tools.
    mask=ob.data.attributes.new('.sculpt_mask','FLOAT','POINT')
    for i,datum in enumerate(mask.data):datum.value=1. if i%n>n//2 else 0.
    return ob

def seat(path):
    new_file('断桥残雪 · 北山路座椅')
    p=datum('WL1 | 103.396 m E',group('00 · 测点'))
    p['east_south']=(103.396,-1863.891);p['axis']=(.994,-.112)
    p['uncertainty']='T04 遮挡铆钉和铁花。细部沿用场景椅架尺度，积雪起伏非实测。'
    chair(p,group('01 · 座椅'))
    col=group('02 · 积雪与融化')
    cap(p,col,'20 · 坐面',X,-.026*Y,.841,.227,.084,
        lambda x,w:.418-.052*w+.32*w*w,46,22,6)
    cap(p,col,'21 · 靠背',X,.25*Y,.845,.041,.074,
        lambda x,w:.767+.028*w,48,16,17)
    for k in (-1,1):
        cap(p,col,'22 · 扶手',-Y,pt(.759*k,-.012,0),.202,.039,.05,
            lambda x,w:.662-1.28*(x-.036)**2,18,14,37+k)
    save_file(path/'BeishanSeat.blend',(1.91,-2.76,1.45),(0,0,.446),53.)

def quay(path):
    new_file("北山路 | 石岸与积雪")
    frame=group("00 · 地理控制点")
    p=datum("WL1 | 104 m E",frame)
    survey=Path(__file__).resolve().with_name('beishan.csv')
    outline=[(float(r['east']),float(r['south'])) for r in csv.DictReader(survey.read_text().splitlines())]
    ox,os=outline[7]
    p['east_south']=(ox,os)
    p['height']=1.091
    p['uncertainty']='北山岸线由当前地形重采样。T04 雪下板缝、收边与排水石采用可调假设。'
    floor=tuple(coat('花岗岩踏面 %d'%(i+1),s,3,51,.61) for i,s in enumerate(
        (0x777879,0x827f7b,0x88827d,0x797578,0x7f7e7b,0x858788,0x7b7872)))
    border=coat('滴水边 | stone',0x888784,3,51,.65)
    runner=coat('侧沟 | crease',0x646464,3,51,.6)
    rng=random.Random(101)
    surf=group("01 · 错缝及压顶")
    shelf=group("02 · 檐雪与退水")
    for i,((x,b),(x1,b1)) in enumerate(zip(outline,outline[1:])):
        h=Clay();height=b1-b;l=x1-x
        def place(u,v,z):
            return V((x-ox+l*u,os-b-height*u+v,z))
        datum(f'断面 {i+1:02}',frame,place(0,0,0),.11)
        def pave(u,v,A,B,z,material):
            start=len(h.vertices);f0=len(h.uv);first_face=len(h.polygons);g=.006
            h.block(((u+v)*.5*l,(A+B)*.5,z-.018),((v-u)*l-g,B-A-g,.036),material,
                axis=0,edge=.0047,tex=(3*u+A,z+1))
            for j in range(start,len(h.vertices)):
                t=h.vertices[j]
                h.vertices[j]=place(t.x/l,t.y,t.z)
                wet=.147*exp(-((t.y-.527)/.169)**2)
                tint=1.-wet+rng.random()*.038
                h.tints[j]=(tint*.97,tint*.976,tint)
            # Horizontal loops use the unbroken, surveyed shoreline
            # coordinates. Vertical faces keep their own metric unwrap.
            for face in h.polygons[first_face:]:
                if max(h.vertices[j].z for j in face)-min(h.vertices[j].z for j in face)<.00011:
                    for j,k in enumerate(face):
                        t=h.vertices[k];v=t.y-os+b+height*t.x/l-height*(x-ox)/l
                        h.uv[f0+j*2]=t.x+ox;h.uv[f0+j*2+1]=v
                f0+=len(face)*2
        # Top faces come last in the bevel profile on some Blender builds.
        # Resolve them by original loop offset instead of tessellation order.
        for j in range(5):
            a=j/5;d=(j+1)/5
            pave(a,d,-.38,.389,-.001,border)
            pave(a,d,.391,.521,-.002,runner)
        for j in range(6):
            A=.524+(4.927-.524)*j/6;B=.524+(4.927-.524)*(j+1)/6
            bounds=[0,.25,.5,.75,1.] if j%2==0 else [0.,.125,.375,.625,.875,1.]
            for a,d in zip(bounds,bounds[1:]):
                pave(a,d,A,B,rng.uniform(-.0014,.0001),rng.choice(floor))
        h.make(f'铺装 {i+1:02}','lakeside/beishan-quay',surf,parent=p)
        if not (3<=i<=10):continue
        # Wind pockets sit on the outside of the coping, never in the
        # player's clear walking lane. Full and slumped shapes share topology.
        q=Clay();targets=[];rows=[]
        for s in range(69):
            a=s/68
            t=x+l*a
            hem=.34+.66*ease(min(1.,min(s,68-s)/5))
            lifted=.032+.008*sin(2.61*t)+.008*cos(6.99*t)+.005*sin(11.57*t)+rng.uniform(-.004,.004)
            drift=.217+.065*cos(t*2.431)+.037*sin(5.47*t)+.012*cos(t*17.)
            strip=[]
            for j in range(14):
                theta=j*tau/14
                u=cos(theta)
                above=sin(theta)
                v=-.046+drift*u*hem*(1+.046*sin(49.*t+u*1.3)+rng.uniform(-.008,.008))
                z=hem*lifted*above+.0017+max(0.,above)*(.005*sin(21*t+14*v))
                strip.append(place(a,v,z))
                targets.append(place(.5+(a-.5)*.984,v*.794,-.008+min(0.,z)*.27))
            rows.append(strip)
        q.sweep(rows,SNOW,soft=True,lengths=[s*l/68 for s in range(69)])
        ob=q.make(f'檐雪 {i+1:02}','lakeside/beishan-drift',shelf,parent=p)
        ob.shape_key_add(name='Snow · 堆雪',from_mix=False)
        key=ob.shape_key_add(name='Thaw · 回落',from_mix=False)
        for vert,target in zip(key.data,targets):vert.co=target
        key.value=0.
        ob['wl_thaw']=key.name
    save_file(path/'NorthQuay.blend',(-4.62,4.754,2.369),(.4,.6,-.22),34.)

if __name__=='__main__':
    seat(workspace())
    quay(workspace())

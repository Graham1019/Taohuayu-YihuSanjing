"""Cropped hipped tiles, shutters and lime reveals of the West Lake gable.
The original envelope including both ridges and four chimney terminals
is kept in the source coordinate system. The glazing is recessed and backed.
"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from veranda import *
floorStart,base,upper,attic,top=-.38,1.46,5.78,10.84,16.18
width,depth=10.18,10.098
r=width*.5
def co(n,c,k,i=462,r=.77):return coat(n,c,k,i,r)
wall=co('石灰与细砂',0xbdb9a9,8)
ground=co('青灰水刷',0x88988e,8)
lintel=co('窗眉压边',0xd9d5c5,8,463)
drip=co('檐底',0x736856,4,463)
plate=co('驳岸',0x8e8c80,4,60)
iron=co('锚环',0x514231,9,464,.44)
zinc=co('泛水',0x666762,9,464,.44)
timber=co('耐水木',0x41261c,5,465)
brass=co('插销',0xb59761,9,464,.36)
transom=co('木窗棂',0x47291e,5,465)
wood=[co('槛板 '+str(j),val,5,466) for j,val in enumerate([0x573126,0x542d21,0x5d3120,0x542d22])]
glass=co('旧玻璃',0x364246,11,467,.28)
dark=co('壁龛暗部',0x231e1a,5,468)
charcoal=co('烟灰',0x28241f,4,469)
def put0(stock,code,name,c,p):return stock.make(name,'lakeside/gable-'+code,c,parent=p)
# Infills and openings are written by the same operation. The back elevation
# uses the first survey's stair doorway and its independently aligned sashes.
windows=[(-2.68,2.592,1.022,2.071,0),(.771,2.592,1.022,2.071,1),(2.969,2.592,1.022,2.071,2),
         (-2.68,upper+.102,.96,2.723,3),(.771,upper+.102,.96,2.723,1),
         (2.969,upper+.102,.96,2.723,1),(-1.699,11.347,.58,1.188,1),(.686,11.396,.902,1.223,1)]
def front(c,p):
    body=Clay();edge=Clay();cornice=Clay();detail=Clay();atticTrim=Clay()
    def face(x0,x1,z0,z1,mat,d=0):
        uv=[(x0,z0),(x1,z0),(x1,z1),(x0,z1)]
        body.face(body.ring([point(x,d,h) for x,h in uv]),uv,mat)
    def triangle(d,back):
        uv=[(-r,attic),(r,attic),(0,top)]
        if back:uv.reverse()
        body.face(body.ring([point(x,d,z) for x,z in uv]),uv,wall)
    def abut(d,x0,dx,k):
        for z,w,h,paint in [(base-.056,.105,.133,lintel),(upper-.056,.152,.132,lintel),
                            (upper-.164,.074,.066,wall)]:
            cornice.block(point(x0,d,z),(dx,w,h),paint,edge=.006)
            detail.block(point(x0,d+k*w*.47,z-h*.421),(dx-.029,.044,.031),drip,edge=.004)
    for a,b,mat in [(floorStart,base,plate),(base,upper,ground),(upper,attic,wall)]:
        for q in [-1,1]:
            xs=q*r
            pts=[point(xs,0,a),point(xs,-depth,a),point(xs,-depth,b),point(xs,0,b)]
            if q<0:pts.reverse()
            body.face(body.ring(pts),[(v.y,v.z) for v in pts],mat)
        face(r,-r,a,b,mat,-depth)
    abut(0.,0.,width,1);abut(-depth,0.,width,-1)
    for s in (-1.,1.):
        for z,w,h in [(base-.056,.105,.133),(upper-.056,.152,.132)]:
            cornice.block(point(s*r,-.5*depth,z),(w,depth-.008,h),lintel,edge=.006)
    triangle(-depth,True)
    face(-r,r,floorStart,base,plate)
    # Cut the eight rectangular light openings out of the wall itself.
    levels=sorted(set([base,upper,attic,top]+[v for x,z,w,h,_ in windows for v in (z,z+h)]))
    def extent(z):return r*(1.-max(0.,(z-attic)/(top-attic)))
    for z0,z1 in zip(levels,levels[1:]):
        if z0<base:continue
        active=[(x-w*.5,x+w*.5) for x,z,w,h,_ in windows if z<(z0+z1)*.5<z+h]
        intervals=list(zip([None]+[v[1] for v in active],[v[0] for v in active]+[None]))
        for a,b in intervals:
            def x0(z):return -extent(z) if a is None else a
            def x1(z):return extent(z) if b is None else b
            uv=[(x0(z0),z0),(x1(z0),z0),(x1(z1),z1)]
            if z1<top:uv.append((x0(z1),z1))
            body.face(body.ring([point(x,0.,z) for x,z in uv]),uv,ground if z0<upper else wall)
    for x,z,w,h,flag in windows:
        lo=x-w*.5;hi=x+w*.5
        front=[point(u,0,t) for u,t in [(lo,z),(hi,z),(hi,z+h),(lo,z+h)]]
        # White lime jambs and a slate drip, framing the recessed pane.
        body.sweep([front,[q+Y*.202 for q in front]],wall,caps=2,cap_paint=dark)
        for s in (-1,1):
            edge.block(point(x+s*(w*.5+.057),.014,z+h*.5),(.124,.113,h+.108),lintel,edge=.008)
            cornice.block(point(x+s*(w*.5+.023),.071,z+h*.5),(.023,.024,h+.003),chun,edge=.003)
            if flag!=3:
                detail.block(point(x+w*.345*s,.038,z-.142),(.117,.115,.138),lintel,edge=.006)
        for y in [z-.038,z+h+.036]:
            edge.block(point(x,.017,y),(w+.278,.148,.109),lintel,edge=.006)
        cornice.block(point(x,.046,z+h+.117),(w+.352,.196,.058),chun,edge=.005)
        cornice.block(point(x,.062,z+h+.144),(w+.402,.238,.024),drip,edge=.004)
        detail.block(point(x,.087,z-.077),(w+.208,.056,.021),drip,edge=.002)
    # Bargeboard follows the two original rakes. Endpoint at the top is
    # the same front/back control pair. The earlier horizontal strip over
    # the entire front gable is absent in the two images.
    for d,sign in [(0.,1),(-depth,-1)]:
        for side in [-1,1]:
            a=point(side*(r+.08),d,attic-.032);b=point(0.,d,top+.036)
            edge.beam(a,b,.296,.146,lintel,edge=.011,across=Y)
            atticTrim.beam(a-Y*sign*.141+Z*.046,b-Y*sign*.141+Z*.046,.036,.044,chun,edge=.005,across=Y)
            atticTrim.beam(a-Y*sign*.149-Z*.041,b-Y*sign*.149-Z*.041,.023,.028,wear,edge=.004,across=Y)
    for stock,code,title in [(body,'s','开洞山墙与朝街背立面'),(edge,'s','窗套和斜檐压顶'),
                       (cornice,'m','窗额与线脚'),(detail,'d','滴水与承托'),(atticTrim,'d','山墙勾线')]:
        put0(stock,code,title,c,p)

def sashes(c,p):
    frame=Clay();sash=Clay();blade=Clay();handles=Clay();pane=Clay()
    for n,(x,z,w,h,flag) in enumerate(windows):
        level=z+h*.757
        # A slight variation of the pane depth eliminates coincident
        # mullion/glass surfaces when viewed at an oblique angle.
        pane.block(point(x,-.179,z+h*.5),(w+.014,.028,h+.012),glass)
        for t in [z+.023,level,z+h-.022]:
            frame.block(point(x,-.132,t),(w,.079,.047),transom,edge=.004)
        for vx in [x-w*.5+.023,x,x+w*.5-.023]:
            frame.block(point(vx,-.129,z+h*.5),(.048,.088,h),timber,edge=.004)
        if flag==3:continue
        for side in [-1,1]:
            # The two flaps of the partially open shutter are hinged at
            # their outer jambs, with one panel swung out toward the lake.
            if flag==2 and side<0:theta=2.025
            elif flag==0:theta=.064 if side<0 else 0.
            else:theta=0.
            origin=point(x+side*(w*.5-.014),.068,z+.012)
            u=-side*cos(theta)*X-sin(theta)*Y
            v=-cos(theta)*Y+side*sin(theta)*X
            r=w*.5-.019
            s=h-.024
            def at(d,t,offset=0.):return origin+d*u+t*Z+offset*v
            def woodwork(a,b,width,thick,stain=spruce):
                sash.beam(a,b,width,thick,stain,edge=.004,across=v)
            for a in [.023,r-.023]:woodwork(at(a,0),at(a,s),.059,.046,timber)
            for t in [.036,s*.42,s-.036]:woodwork(at(.043,t),at(r-.043,t),.063,.073,wood[1])
            for b,e in [(.072,s*.42-.035),(s*.42+.035,s-.072)]:
                panels=max(3,round((e-b)/.056))
                delta=(e-b)/panels
                for j in range(panels):
                    start=b+delta*j
                    # Pitched louvers. Daylight gaps reveal the dark glass.
                    normal=(v+Z*.526).normalized()
                    h0=start+delta*.5
                    blade.beam(at(.044,h0),at(r-.044,h0),.013,delta*1.09,
                        mix.choice(wood),edge=.002,across=normal,tex=(mix.random(),.337))
            for t in [s*.15,s*.84]:
                handles.beam(at(.014,t,.032),at(r*.46,t,.032),.012,.034,iron,edge=.003,across=v)
                hinge=at(.022,t,.036)
                handles.pipe(hinge-.054*Z,hinge+.054*Z,.014,iron,count=7)
                handles.pipe(hinge+.04*Z,hinge+.06*Z,.018,brass,count=7)
            if w>.66:
                handles.twig([at(r-.031,.46*s,.022),at(r-.031,.46*s,.049),
                   at(r-.031,.46*s+.122,.049),at(r-.031,.46*s+.122,.022)],.008,brass,count=5,up=X)
    for piece,lod,name in [(pane,'s','退入墙内的玻璃'),(frame,'m','框与横撑'),(sash,'m','百叶扇框架'),
        (blade,'d','斜嵌百叶'),(handles,'f','铁铰与铜闩')]:
        put0(piece,lod,name,c,p)


def shell(c,p):
    skin=Clay();bedding=Clay();clayTiles=Clay();ridge=Clay();basePipe=Clay()
    # Side-by-side clay tiles meeting the gable returns. No second,
    # co-planar roof membrane at the eave or behind the two pots.
    y0=attic-.053
    for s in (-1,1):
        def mv(t,d,h=0):return point(s*r*(1.-t),-d,y0+(top-y0)*t+h)
        # A thin solid deck spans the entire pitch.
        shape=[mv(i,j) for i,j in [(0,0),(0,depth),(1,depth),(1,0)]]
        if s<0:shape.reverse()
        skin.sweep([[v-Z*.098 for v in shape],shape],shade,caps=3)
        bedding.beam(mv(0,-.081,-.036),mv(0,depth+.081,-.036),.157,.14,timber,edge=.008)
        crows=26
        for j in range(crows):
            t0=j/crows;t1=(j+1.045)/crows
            pitch0=.117;pitchN=depth-.117
            # One broad lapped sheet per course reads the raking shadow
            # before individual barrel tiles become visible.
            a,b=(pitch0,pitchN) if s>0 else (pitchN,pitch0)
            bedding.patch([[mv(t,d,h) for d in [a,b]] for t,h in [(t0,.001),(t0,.038),(t1,.009)]],mix.choice(red))
        for k in range(53):
            d=pitch0+(k+.5)*(pitchN-pitch0)/53
            for j in range(crows):
                t0=j/crows;t1=(j+.998)/crows
                rows=[]
                for t,lip in [(t0,.031),(t0,.057),(t1,.026)]:
                    row=[mv(t,d+s*a,lip+h) for a,h in [(-.056,0.),(-.037,.031),(-.003,.039),(.018,.034),(.047,0.)]]
                    rows.append(row)
                clayTiles.patch(rows,mix.choice(red))
        # Half-round gutter, open on top with two rolled edges.
        pos=mv(0,0,-.066)+s*X*.072
        rings=[]
        for endpoint in [0,depth]:
            v=pos+Y*endpoint
            rim=[v+radius*(X*cos(t*pi/10)-Z*sin(t*pi/10)) for radius,ts in
                 [(.075,range(11)),(.063,range(10,-1,-1))] for t in ts]
            rings.append(rim)
        basePipe.sweep(rings,zinc,caps=3)
        for x in [-.069,.069]:basePipe.pipe(pos+X*x,pos+X*x+Y*depth,.007,zinc,count=5)
        for j in range(11):
            q=pos+Y*(.21+j*(depth-.42)/10)
            basePipe.twig([q+X*.079*cos(a*pi/9)-Z*.079*sin(a*pi/9) for a in range(10)],.011,iron,count=5,up=Y)
    bedding.pipe(point(0,0,top),point(0,-depth,top),.087,crest,count=10)
    for j in range(34):
        a=point(0,-j*depth/34,top)
        ridge.spin([(.111,0.),(.112,.038),(.102,.049),(.093,depth/34+.007)],mix.choice(red),
                   12,origin=a,axis=Y,u=X,cap=3)
    for x,d,y,h in [(-.746,-.422,14.5,16.939),(4.389,-.798,10.611,15.123)]:
        height=h-y
        skin.block(point(x,d,(y+h)*.5),(.86,.596,height),wall,edge=.014)
        for z,w,b,t,k in [(h-.243,1.081,.786,.091,lintel),(h-.112,.968,.716,.162,chun),
                            (h-.048,1.064,.749,.086,lintel)]:
            bedding.block(point(x,d,z),(w,b,t),k,edge=.009)
        for n in [-.179,.179]:
            # The centre between the two mouths is kept at the two
            # observed high/low chimney controls. Bores are recessed.
            loc=point(x+n,d,h)
            bedding.spin([(.148,-.04),(.154,.023),(.13,.053),(.13,.249),(.144,.257),
                          (.144,.293),(.133,.302),(.099,.302,charcoal),(.098,.249,charcoal),
                          (.103,.003,charcoal),(.129,.003)],chun,16,origin=loc,cap=0,cyclic=True)
            ridge.pipe(loc+Z*.007,loc+Z*.016,.109,charcoal,count=16)
            ridge.spin([(.14,.204),(.14,.225),(.127,.225),(.127,.204)],drip,16,
                       origin=loc,cap=0,cyclic=True)
    for piece,lod,name in [(skin,'s','坡底与烟道'),(bedding,'m','红陶泛水与烟囱'),(clayTiles,'d','两坡逐片筒瓦'),
                           (ridge,'d','脊盖与烟口'),(basePipe,'d','承雨槽与铸铁钩')]:
        put0(piece,lod,name,c,p)
def plumbing(c,p):
    # Linings, brackets, small slip joints and vents at the water face.
    conduit=Clay();bands=Clay();covers=Clay()
    for x,end in [(-4.841,-5.16),(4.56,5.172)]:
        path=[point(x,.326,.61),point(x,.30,.737),point(x,.09,.924),point(x,.09,10.262),
              point(x,.102,10.359),point(end,.097,10.532),point(end,-.076,10.603)]
        conduit.twig(path,.044,zinc,count=10,up=X)
        for i,h in enumerate([.976,1.71,3.911,5.583,6.733,9.175,10.281]):
            a=point(x,.09,h)
            bands.spin([(.057,-.036),(.059,-.023),(.054,.019),(.059,.026),(.054,.035)],
                       iron if i%2 else zinc,12,origin=a)
            bands.block(a+Y*.049,(.164,.138,.028),iron,edge=.005)
            for s in (-.07,.07):bands.pipe(a+X*s+Y*.043,a+X*s-Y*.026,.01,iron,count=6)
    for k in range(6):
        x=-4.325+k*1.555
        y=1.664
        covers.block(point(x,.025,y),(.198,.075,.145),dark,edge=.011)
        for i in range(4):
            covers.beam(point(x-.101,.067,y-.052+i*.033),point(x+.101,.067,y-.052+i*.033),.026,.011,iron)
    put0(conduit,'m','落水管 · 贴墙转弯',c,p)
    put0(bands,'f','承插管箍',c,p)
    put0(covers,'d','勒脚通气百叶',c,p)
def master(folder):
    new_file('常宅 · 主山墙与背脊')
    p=datum('临水墙面 · 不动控制点',group('00 · 立面'))
    p['control']='模型沿用既有主山墙、背湖屋脊与高低烟道。阳台为同原点的 WestFacing.blend。'
    p['reference']='1601/1604 可辨窗套双框、浅墙分色、红瓦、双管与阴影线。背侧与缝宽据构造推断。'
    p['axis']=(.22,.9755)
    front(group('01 · 山墙与窗洞'),p)
    sashes(group('02 · 玻璃、格心与木百叶'),p)
    shell(group('03 · 两坡与烟囱'),p)
    plumbing(group('04 · 落水与通风'),p)
    save_file(folder/'GableHouse.blend',(-12.22,-21.117,13.923),(.153,2.17,8.738),42.)
if __name__=='__main__':master(workspace())

"""Yudai bridge: three lintel openings on the original pavilion axis.

The bearing widths and post positions are independently editable. The
photos support the visible middle faces, not the dimensions of the shoes.
Blender -t 1 -b --python-exit-code 1 -P yudai.py -- PATH.blend
"""
import math,random,sys
from pathlib import Path
from math import sin,cos,pi
HERE=Path(__file__).resolve().parent
if str(HERE) not in sys.path:sys.path.insert(0,str(HERE))
from stonework import (Shell,finish,startup,group,camera,sunlight,destination,save,
                       patina,patina_group)
from survey_routes import bridges
from causeway import fascia,clip,keyframe
from masonry import arc

R=4.45
TOP=4.475
END=16.
BASE=1.205
W=4.7
Z=W-.134
AXIS=3.386
BODY=.598
LOW=.887
BEARING=1.086
LAND=8.045
K=(TOP-BASE)/(END-R)
DEPTH=4.718


def height(x):
    return TOP-max(0.,abs(x)-R)*K


def series(start,end,n,rng,offset,drift):
    items=arc(start,end,n)
    return [items[0]]+[x+offset+rng.uniform(-drift,drift) for x in items[1:-1]]+[items[-1]]


def ends(a):
    return zip(a,a[1:])


def oriented(shell,a,b,y0,y1,depth,mat,shade,breakage=.007):
    # Bed, tool mark and a weighted facet at the front arris. Sills refer to
    # the full block bounds. Leave a real gap for the dark mortar at each edge.
    u,v=b[0]-a[0],b[1]-a[1]
    q=math.hypot(u,v)
    if q<.043 or y1-y0<.032:return
    n=(v/q,-u/q)
    d=min(breakage,q*.084,.149*(y1-y0))
    rings=[]
    for delta,offset,tint in ((.001,-depth,.692),(.001,-d,.861),(d,0.,1.)):
        ring=[]
        for s,t in ((delta,y0+delta),(q-delta,y0+delta),(q-delta,y1-delta),(delta,y1-delta)):
            ring.append((a[0]+n[0]*offset+u*s/q,t,a[1]+n[1]*offset+v*s/q))
        rings.append(shell.line(ring,shade*tint))
    shell.face(rings[0],mat)
    shell.stitch(rings[0],rings[1],mat)
    shell.stitch(rings[1],rings[2],mat)
    shell.face(rings[2],mat)


class JadeBridge:
    def __init__(self):
        s=bridges()['yudai']
        self.scene=startup('玉带 · 三孔桥身',(s.center[0],0.,s.center[1]),s.unit)
        self.rng=random.Random(15951603)
        self.gn=patina_group()
        names=['分水与压脚','承托、墩帽和梁端','桥台与阴角','横梁 · 跨中和坡段',
               '中路与踏步','雪花白栏 · 十九间','望柱和二层帽','题记、岸线和通航控制']
        self.cols=[group(self.scene.collection,'%02d · '%(i+1)+n,i+1) for i,n in enumerate(names)]
        def stone(name,c):return finish(name,c,.862,4,-235)
        self.shale=stone('玉带 · 背水阴石','7a756b')
        self.body=stone('玉带 · 九条顺石','b7aa94')
        self.wall=stone('玉带 · 东西桥台','a29a89')
        self.sharp=stone('玉带 · 分水尖','b8ac9b')
        self.pad=stone('玉带 · 梁座','aa9f8d')
        self.shoe=stone('玉带 · 燕尾压脚','80796e')
        self.sun=stone('玉带 · 过梁','bfb6a5')
        self.joint=finish('嵌缝 · 隐接','54514d',.815)
        self.damp=finish('潮石 · 分水条沟','515545',.93)
        self.mould=finish('玉带 · 磨边','928876',.871)
        self.slate=finish('灰白宽踏步','a59b8d',.853)
        self.tile=finish('坡心条石','888679',.802)
        self.chamfer=finish('踏步磨圆','b2a898',.751)
        self.post=finish('雪花白 · 石柱','bcb5a3',.727,4,-71)
        self.rail=finish('雪花白 · 栏板','b8b09f',.801,4,-71)
        self.light=finish('雪花白 · 亮沿','c4bda9',.74,4,-71)
        self.slot=finish('双眼 · 孔喉','948b79',.854,4,-71)
        self.water=finish('滴水 · 水线','745e45',.62,9)

    def put(self,i,shell,name,layer,gn=.0,bevel=.0):
        if not shell.f:return
        obj=shell.make(self.cols[i],'玉带桥 · '+name,'yudai-'+layer if layer else '',
                       bevel,1,closed=True)
        if gn:patina(obj,self.gn,gn)
        return obj

    def pier(self,k):
        c=k*AXIS
        core,wall,nose=Shell(),Shell(),Shell()
        # The central prism is recessed behind every ashlar. The horizontal
        # section has six sides plus a small flat at each cutwater tip.
        foot=.106
        crown=3.304
        tooth=.663
        def profile(y,h,d,run):
            return [(c+x,y,z) for x,z in [(-h,-d),(-.026,-d-run),(.026,-d-run),(h,-d),
                                          (h,d),(.026,d+run),(-.026,d+run),(-h,d)]]
        core.loft([profile(y,BODY-.041,DEPTH-.012,tooth-.029) for y in (-.22,crown+.032)],
                  self.shale)
        core.loft([profile(y,w,d,l) for y,w,d,l in [
              (-1.46,BEARING,4.763,.747),(-.118,BEARING,4.763,.747),
              (.058,BEARING,4.763,.747),(.094,.955,4.753,.718),(.126,.779,4.737,.699),
              (.161,.636,4.702,.662)]],self.shoe,.805)
        # Alternate headers at the point of the prow. The faces use their
        # own returns and align with the long courses on the cheeks.
        rows=arc(foot,crown,13)
        for row,(a,b) in enumerate(ends(rows)):
            shade=self.rng.uniform(.921,1.056)*(.846 if row==0 else 1.)
            for sign in (-1,1):
                width=BODY+self.rng.uniform(-.0018,.0021)
                xs=series(-DEPTH,DEPTH,9,self.rng,.231*(-1 if row%2 else 1),.081)
                for za,zb in ends(xs):
                    p,q=(c+sign*width,za+.003),(c+sign*width,zb-.003)
                    if sign<0:p,q=q,p
                    shade0=shade*self.rng.uniform(.948,1.062)
                    runoff=.861 if za<-.1 and zb< -3.47 and row in (0,1,8,9,10) else 1.
                    oriented(wall,p,q,a+.003,b-.003,.077,self.body,shade0*runoff)
                def at(s):
                    return (c+s*(BODY-.022),sign*(DEPTH+tooth*(1-abs(s))))
                cuts=[-1.,-.491,.489,1.] if row%2 else [-1.,-.697,.69,1.]
                for p,q in ends(cuts):
                    if p<=0<=q:
                        # One alternating solid header wraps the tip.
                        poly=[at(p),(c-.026,sign*(DEPTH+tooth)),(c+.026,sign*(DEPTH+tooth)),
                              at(q),(c+.527*q,sign*(DEPTH-.048)),(c+.527*p,sign*(DEPTH-.048))]
                        mid=sign*(DEPTH+tooth*.489)
                        levels=[]
                        for y,r in ((a+.004,.981),(a+.012,1.),(b-.012,1.),(b-.004,.981)):
                            levels.append([(c+(x-c)*r,y,mid+(z-mid)*r) for x,z in poly])
                        nose.loft(levels,self.sharp,shade*self.rng.uniform(.941,1.024))
                    else:
                        u,v=at(p+.004),at(q-.004)
                        if sign>0:u,v=v,u
                        oriented(nose,u,v,a+.0035,b-.0035,.063,self.sharp,shade,.006)
        self.put(0,core,'压脚与尖墩 · '+str(k),'s',.676)
        self.put(0,wall,'墩身错缝 · '+str(k),'m',.498)
        self.put(0,nose,'分水鼻 · '+str(k),'m',.593)
        self.cap(c)

    def cap(self,c):
        slab,brackets,pegs=Shell(),Shell(),Shell()
        def block(s,w,d,y0,y1,mat,shade=1.):
            s.block(c-w,c+w,y0,y1,-d,d,mat,shade)
        block(slab,.769,4.793,3.271,3.466,self.pad)
        block(slab,BEARING,4.791,3.416,3.612,self.sun)
        for side in (-1,1):
            p=side*4.729
            ends=[(-.164,-.081),(.226,-.081),(.351,-.042),(.351,.048),
                  (.321,.064),(.216,.112),(-.164,.112)]
            brackets.course(c-1.069,c+1.069,3.404,3.404,p,
                           [(side*d,h) for d,h in ends],self.pad)
            for i in range(-2,3):
                x=c+i*.406
                # Five cantilevered stone ends under the outer course.
                section=[(-.103,.028),(.214,.028),(.246,-.023),(.284,-.054),
                         (.339,-.077),(.356,-.129),(.326,-.148),(-.103,-.148)]
                brackets.course(x-.145,x+.145,3.414,3.414,p,[(side*d,t) for d,t in section],
                                 self.shale,self.rng.uniform(.813,1.053))
                pegs.loft([[(x+r*cos(j*pi/8),3.319+r*sin(j*pi/8),p+side*d)
                    for j in range(16)] for d,r in ((.283,.077),(.367,.074),(.38,.062))],
                    self.body,.896)
            # Short splayed corbels just behind the fascia.
            for k in (-1,1):
                braces=[(c+.63*k,3.508),(c+.94*k,3.46),(c+1.09*k,3.885),(c+.786*k,3.866)]
                brackets.extrude(braces,p-side*.242,p+side*.125,self.sun,.817)
        self.put(1,slab,'墩帽 · 支座横梁','s',.429)
        self.put(1,brackets,'挑梁与五垫','m',.27,.006)
        self.put(1,pegs,'承托端纹','d',.25)

    def abutment(self,k):
        # Both returns maintain the measured upper face; the foot and
        # corbel leave 3.0 and 3.2 m respectively at their narrowest.
        low=AXIS+BEARING+(3.2 if k>0 else 3.)
        core,side,inner,top=Shell(),Shell(),Shell(),Shell()
        def level(x):
            return height(x)-.728
        core.extrude([(k*m,v) for m,v in ((LAND+.032,-1.),(END,-1.),
                (END,level(END)),(LAND+.032,level(LAND+.032)))],
                -W+.065,W-.065,self.shale)
        core.extrude([(k*m,v) for m,v in ((low,-.865),(END,-.865),(END,.056),
                 (LAND+.18,.084),(LAND,.077),(low,.053))],
                 -W+.021,W-.021,self.shoe)
        upper=level(LAND)
        rows=arc(.054,upper,8)
        for j,(a,b) in enumerate(ends(rows)):
            last=min(END,R+(TOP-.728-a)/K)
            poly=[(LAND,a+.004),(last-.016,a+.004)]
            if level(last-.016)>b:poly.append((last-.016,b-.004))
            else:
                poly.extend([(last-.016,level(last-.016)),(R+(TOP-.728-b)/K,b-.004)])
            poly.append((LAND,b-.004))
            for sign in (-1,1):
                x=LAND
                while x<last-.025:
                    e=min(last,x+self.rng.uniform(.865,1.263))
                    if last-e<.318:e=last
                    pts=clip(clip(poly,x+.004,1),e-.004,-1)
                    if pts:
                        tone=self.rng.uniform(.912,1.095)*(.841 if a<.231 else 1.)
                        fascia(side,[(k*u,v) for u,v in pts],sign*(W-.084),
                               sign*(W+.006),self.wall,self.shale,tone,j+e*.66)
                    x=e
            zs=series(-W,W,9,self.rng,.237*(-1 if j%2 else 1),.087)
            for za,zb in ends(zs):
                p,q=(k*LAND,za+.004),(k*LAND,zb-.004)
                if k>0:p,q=q,p
                oriented(inner,p,q,a+.004,b-.004,.093,self.wall,
                         self.rng.uniform(.868,1.031)*(.711 if za<-3.96 else 1.))
        top.extrude([(k*x,y) for x,y in ((low,level(LAND)-.265),(LAND+.12,level(LAND)-.228),
                   (LAND+.12,level(LAND+.12)+.097),(low,level(low)+.061))],
                   -W-.024,W+.024,self.sun,.913)
        self.put(2,core,'台身与脚石','s',.42)
        self.put(2,side,'两岸逐列斜收','m',.53)
        self.put(2,inner,'桥台垂向回纹','m',.627)
        self.put(2,top,'边孔承梁','m',.511,.015)

    def crossing(self):
        spine,mould,tiles,soffit=Shell(),Shell(),Shell(),Shell()
        # Deep central timber-coloured soffit at the back of a shallower,
        # stepped stone cornice. The clear horizontal head is at y=3.588 m.
        spine.block(-R,R,TOP-.445,TOP-.013,-W,W,self.pad)
        spine.block(-R,R,TOP-LOW+.023,TOP-.421,-W+.212,W-.212,self.shale)
        for j,(a,b) in enumerate(ends(arc(-W+.186,W-.186,9))):
            soffit.block(-R+.013,R-.013,TOP-LOW,TOP-LOW+.077,a+.004,b-.004,
                         self.body,.831+self.rng.random()*.113)
        for k in (-1,1):
            def deck(x):
                y=height(x)
                return [(x*k,y+h,z) for z,h in [(-W,-.474),(W,-.474),(W,-.082),(-W,-.082)]]
            spine.loft([deck(R),deck(END)],self.wall)
            # The outer ribs are visible from both banks, not added
            # solely to the front of the structure.
            for z0,z1 in ends(arc(-W+.114,W-.114,7)):
                spine.course(k*R,k*END,TOP,BASE,0.,[(z0+.001,-.749),(z1-.001,-.749),(z1-.001,-.456),
                            (z0+.001,-.456)],self.pad)
                soffit.course(k*R,k*END,TOP,BASE,0.,
                    [(z0+.005,-.763),(z1-.005,-.763),(z1-.005,-.731),(z0+.005,-.731)],
                    self.sun,.794+self.rng.uniform(-.048,.128))
        for k in (-1,1):
            def sweep(body,profile,mat,tone=1.):
                body.loft([[(x,height(x)+h,k*(W+z)) for z,h in profile]
                             for x in (-END,-R,R,END)],mat,tone)
            sweep(spine,[(-.379,-.393),(.031,-.393),(.031,-.345),(.058,-.328),
                 (.058,-.126),(.075,-.103),(.075,-.069),(.068,-.055),
                 (-.379,-.055)],self.wall)
            sweep(mould,[(-.256,-.587),(.019,-.587),(.048,-.558),(.068,-.435),
                 (.063,-.412),(-.161,-.407),(-.256,-.343)],self.sun)
            sweep(mould,[(-.108,-.427),(.051,-.427),(.051,-.393),(.029,-.371),
                         (-.108,-.371)],self.mould,.79)
            sweep(mould,[(.059,-.257),(.077,-.247),(.076,-.228),(.045,-.213),
                         (.041,-.253)],self.mould)
            for a,b in ((-R,R),(-END,-R),(R,END)):
                n=5 if a==-R else 7
                for x0,x1 in ends(arc(a,b,n)):
                    l,r=x0+.005,x1-.005
                    mould.course(l,r,height(l),height(r),k*W,[(k*s,v) for s,v in
                         [(-.331,-.11),(.076,-.11),(.088,-.095),(.088,-.039),(.079,-.012),
                          (-.019,.005),(-.331,.005)]],self.rail,self.rng.uniform(.86,1.029))
        # Ten unequal flag rows under the pavilion. Keep the post feet
        # and all the collision planes on the original centre line.
        for i,(a,b) in enumerate(ends(arc(-R,R,10))):
            split=.176 if i%2 else -.166
            row=[-W+.18,-2.67+split,-1.079+split,1.046+split,2.753+split,W-.18]
            for v,w in ends(row):
                tiles.block(a+.004,b-.004,TOP-.049,TOP+.005,v+.003,w-.003,
                            self.slate,self.rng.uniform(.943,1.072))
        self.put(3,spine,'梁、坡基与起翘缝','s',.447)
        self.put(3,soffit,'深梁底 · 分缝与反光','m',.364,.009)
        self.put(3,mould,'压线 · 挑口与雨水线','m',.405)
        self.put(4,tiles,'亭内 · 交错铺板','d',.238,.004)

    def ramp(self,k):
        bed,steps,riser,treads=Shell(),Shell(),Shell(),Shell()
        # Broad centre ramp, low riser and flanking stair. The analytic
        # walking surface follows the noses to within one half-riser.
        bed.course(k*R,k*END,TOP,BASE,0.,
            [(-1.092,-.117),(1.092,-.117),(1.092,-.012),(-1.092,-.012)],self.tile,.881)
        rows=arc(R,END,29)
        for j,(a,b) in enumerate(ends(rows)):
            t=height(.5*(a+b))+.014
            for side in (-1,1):
                a0=a+.002
                b0=b-.002
                w0,w1=1.13,W-.233
                def outline(z):
                    return [(x*k,y,z*side) for x,y in ((a0,t-.19),(b0,t-.19),(b0,t-.027),
                              (b0-.006,t-.013),(b0-.013,t),(a0,t))]
                steps.loft([outline(w0),outline(w1)],self.slate,self.rng.uniform(.928,1.055))
                treads.block(k*(b-.053),k*(b-.022),t-.017,t+.0017,
                             side*(w0+.021),side*(w1-.025),self.chamfer,.836)
                seam=side*1.082
                riser.course(a0*k,b0*k,height(a0),height(b0),seam,
                           [(-.089,-.095),(.089,-.095),(.089,.089),(.072,.104),
                            (-.071,.104),(-.089,.089)],self.post,
                           self.rng.uniform(.939,1.072))
            width=1.056
            steps.course(k*(a+.004),k*(b-.004),height(a+.004),height(b-.004),0.,
                        [(-width,-.027),(width,-.027),(width,.008),(-width,.008)],
                        self.tile,self.rng.uniform(.92,1.051))
        self.put(4,bed,'坡面 · 连续承托','s')
        self.put(4,steps,'二十九级踏步与坡心','m',.238)
        self.put(4,riser,'坡肩 · 双收线','m',.483)
        self.put(4,treads,'步口 · 磨蚀','d',.273)

    def panel(self,shell,a,b,z):
        # One watertight slab with two independent tunnels. Both halves
        # share the vertices at the centre of the web. The bores rake with
        # the line of the tread; the head and the jambs stay plumb.
        shade=self.rng.uniform(.947,1.061)
        l=a+.094
        r=b-.094
        mid=(l+r)*.5
        shape=[(cos(i*pi/8),sin(i*pi/8)) for i in range(16)]
        body=[(u/max(abs(u),abs(v)),v/max(abs(u),abs(v))) for u,v in shape]
        def eye(u,v):
            d=(abs(u)**3.8+abs(v)**3.8)**(1./3.8)
            return u/d,v/d
        eyes=[eye(u,v) for u,v in shape]
        shared={}
        for x0,x1 in ((l,mid),(mid,r)):
            x=(x0+x1)*.5
            edges=[]
            cores=[]
            web=[]
            for sign in (-1,1):
                outside=[]
                for u,v in body:
                    dx=x+u*(x1-x0)*.5
                    dz=sign*.083
                    y=height(dx)+.397+.263*v
                    onWeb=abs(dx-mid)<.0000001
                    key=(sign,round(v,6))
                    if onWeb and key in shared:i=shared[key]
                    else:
                        i=shell.line([(dx,y,z+dz)],shade)[0]
                        if onWeb:shared[key]=i
                    outside.append(i)
                    if sign<0:web.append(onWeb)
                edges.append(outside)
                cur=outside
                for w,h,d,tone,mat in ((.177,.179,.083,.996,self.rail),
                          (.161,.163,.076,1.033,self.light),(.147,.147,.055,.922,self.slot)):
                    ring=shell.line([(x+u*w,height(x+u*w)+.393+v*h,z+sign*d)
                                     for u,v in eyes],shade*tone)
                    shell.stitch(cur,ring,mat)
                    cur=ring
                cores.append(cur)
            shell.stitch(*cores,self.slot,soft=True)
            one,two=edges
            for i in range(16):
                j=(i+1)%16
                if not web[i] or not web[j]:
                    shell.face([one[i],one[j],two[j],two[i]],self.rail)

    def crest(self,cap,grooves,x,z):
        # Restrained faceted bud over the square shoulder visible in both
        # long views. Six shallow flutes terminate in a smooth bead.
        y=height(x)
        tone=self.rng.uniform(.934,1.061)
        rows=[]
        for dy,r,w in ((.86,.097,0.),(.896,.082,.0),(.912,.081,.0),(.938,.10,.017),
                       (.976,.127,.046),(1.036,.123,.053),(1.091,.098,.039),
                       (1.129,.061,.023),(1.151,.021,.0)):
            line=[]
            for i in range(12):
                a=i*pi/6
                rad=r*(1-w*cos(a*6.))
                line.append((x+rad*cos(a),y+dy,z+rad*sin(a)))
            rows.append(line)
        cap.loft(rows,self.post,tone,soft=True)
        collar=[[(x+r*cos(j*pi/8),y+dy,z+r*sin(j*pi/8)) for j in range(16)]
                for r,dy in ((.081,.888),(.093,.893),(.093,.904),(.081,.909))]
        grooves.loft(collar,self.light,tone)

    def parapet(self,k):
        z=Z*k
        posts,slots,cap,fillet,grooves=Shell(),Shell(),Shell(),Shell(),Shell()
        row=arc(-END,-R,7)[:-1]+arc(-R,R,5)[:-1]+arc(R,END,7)
        for i,x in enumerate(row):
            y=height(x)
            w=.241 if i in (7,12) else .222
            posts.shaft(x,z,[(y-.046,w,w+.031),(y+.814,w,w+.031),(y+.858,w-.013,w+.021),
                              (y+.889,w-.043,w-.014)],self.post,
                              self.rng.uniform(.947,1.064),corner=.011)
            fillet.shaft(x,z,[(y-.019,w+.052,w+.052),(y+.127,w+.052,w+.052),
                         (y+.163,w+.002,w+.002)],self.mould,.915,corner=.013)
            self.crest(cap,grooves,x,z)
        for a,b in ends(row):
            self.panel(slots,a,b,z)
            l,r=a+.088,b-.088
            posts.course(l,r,height(l),height(r),z,[(-.127,-.013),(.127,-.013),
                         (.127,.119),(.114,.146),(.087,.166),(-.087,.166),(-.127,.15)],self.mould)
            posts.course(l,r,height(l),height(r),z,[(-.099,.628),(.099,.628),(.112,.661),
                        (.112,.783),(.091,.811),(-.091,.811),(-.111,.783),(-.111,.663)],self.rail)
            fillet.course(l,r,height(l),height(r),z,[(-.108,.653),(.108,.653),
                         (.121,.665),(.117,.693),(-.117,.693),(-.121,.665)],self.post,.968)
            fillet.course(l,r,height(l),height(r),z,[(-.117,.759),(.117,.759),(.12,.775),
                          (.104,.794),(-.104,.794),(-.119,.775)],self.light,1.026)
        self.put(5,posts,'栏肩 · 七、五、七','s',.437)
        self.put(5,slots,'双眼板 · 透空三十八眼','m',.497)
        self.put(5,fillet,'栏顶叠涩 · 两道白线','d',.316)
        self.put(6,cap,'望柱 · 六棱浅瓣','m',.368)
        self.put(6,grooves,'莲颈 · 两级退台','d',.421)

    def fixings(self):
        # Small spouts and the grooved outer drip edge visible when looking
        # up from the water. No modern nameplates are inferred from the views.
        spouts,grooves=Shell(),Shell()
        for k in (-1,1):
            for x in (-9.27,-5.451,-1.776,1.776,5.451,9.27):
                y=height(x)-.18
                spouts.course(x-.043,x+.043,y,y,k*W,[(k*z,v) for z,v in
                          ((.031,-.037),(.21,-.076),(.208,-.056),(.031,-.016))],self.water)
                for dx in (-.043,.043):
                    spouts.course(x+dx-.006,x+dx+.006,y,y,k*W,[(k*z,v) for z,v in
                          ((.048,-.029),(.207,-.075),(.204,-.031),(.048,.017))],self.water)
            grooves.loft([[(x,height(x)+h,k*(W+z)) for z,h in
                            ((.025,-.55),(.052,-.559),(.056,-.553),(.052,-.542),(.032,-.536))]
                            for x in (-END,-R,R,END)],self.mould,.874)
        self.put(3,spouts,'泄水嘴 · 短铜槽','f',.127,.002)
        self.put(3,grooves,'水线 · 梁下收口','f',.138)

    def guides(self):
        c=self.cols[-1]
        keyframe(c,'三孔 · 净跨与控制面',(0.,0.,0.),dict(
           clear_middle=4.6,cutwater=BODY*2,header=TOP-LOW,base=BASE,
           sill=LAND,datum='BRIDGE_SURVEY.md · P1595 / N1603'))
        self.scene.camera=camera(c,'玉带 · 桥腹',(-.311,1.196,-19.28),(0,2.81,.12),46)
        camera(c,'双眼 · 正读',(-.381,4.962,-6.832),(.072,4.954,-4.518),32)
        camera(c,'墩身 · 分水',(4.531,.68,7.643),(3.258,1.527,3.813),46)
        sunlight(c,(-.49,.798,.749))

    def build(self):
        self.crossing()
        for k in (-1,1):
            self.pier(k)
            self.abutment(k)
            self.parapet(k)
            self.ramp(k)
        self.fixings()
        self.guides()
        from yudai_roof import tiles
        tiles(self)
        from yudai_hall import Hall
        Hall(self).make()


if __name__=='__main__':
    path=destination()
    bridge=JadeBridge()
    bridge.build()
    save(path,(0.,2.81,.12),24.,(-3.,2.,-6.))

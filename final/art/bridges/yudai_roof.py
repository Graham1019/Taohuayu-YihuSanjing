"""Tiles and pierced crest of the Jade Belt bridge, keyed to both roof frames.

The matching yudai_hall module provides columns, brackets and window frames.
The tile bed and each of the eight return tips are welded shells. The hidden
timber mortises are an interpretation, not a survey of the roof interior.
"""
from math import sin,cos,pi
from mathutils import Vector as V
from masonry import arc
from stonework import Shell,finish,group,camera


def grain(shell,rings,mat,tone=1.,soft=False):
    """Unroll the actual cut section. Each beam has its own longitudinal U."""
    start=len(shell.uv)+1
    ids=shell.loft(rings,mat,tone,soft=soft)
    along=0.
    for i,(a,b) in enumerate(zip(ids,ids[1:])):
        u=along+(V(rings[i+1][0])-V(rings[i][0])).length
        v=0.
        for g in range(len(a)):
            j=(g+1)%len(a)
            new=v+(V(rings[i][g])-V(rings[i][j])).length
            shell.uv[start+i*len(a)+g]={a[g]:(along,v),a[j]:(along,new),
                                        b[j]:(u,new),b[g]:(u,v)}
            v=new
        along=u


def timber(shell,start,end,wide,high,mat,tone=1.,chamfer=.011):
    start,end=V(start),V(end)
    axis=(end-start).normalized()
    up=V((0,1,0)) if abs(axis.y)<.95 else V((1,0,0))
    transverse=axis.cross(up).normalized()
    lift=transverse.cross(axis)
    x,y,d=wide*.5,high*.5,min(chamfer,wide*.19,high*.19)
    ring=[(-x+d,-y),(x-d,-y),(x,-y+d),(x,y-d),(x-d,y),(-x+d,y),
          (-x,y-d),(-x,-y+d)]
    grain(shell,[[(p+transverse*a+lift*b)[:] for a,b in ring] for p in (start,end)],mat,tone)


class Canopy:
    def __init__(self,B):
        self.B=B
        B.cols.extend([group(B.scene.collection,label,color) for label,color in
                       [('09 · 重檐 · 下层水面回廊',5),('10 · 重檐 · 上层歇山',2),
                        ('11 · 菱花空脊、嵌石与回纹',1)]])
        self.tile=finish('小青瓦 · 旧灰','3a4544',.68,7,235)
        self.ridge=finish('接脊 · 石灰泛青','505958',.748,7,235)
        self.roll=finish('筒瓦 · 浸水泛青','4c5351',.63,7,235)
        self.round=finish('瓦当 · 风化','626563',.734,7,235)
        self.wood=finish('椽枋 · 烟栗','875332',.786,5)
        self.board=finish('望板 · 旧松','b08961',.812,5)
        self.beam=finish('梁檩 · 木红','8a4830',.693,5)
        self.edge=finish('连檐 · 深栗','573a2b',.691,5)
        self.stone=finish('脊心 · 方片','958f7f',.75,4,-71)
        self.deep=finish('瓦当 · 暗边','313a39',.794,7,235)

    def hip(self,shell,p,d,curl,tEnd):
        # The first six segments straddle the valley. The distal section
        # has a rectangular seat which tapers into one continuous bent tip.
        up=V((0,1,0))
        out=V((d.x,0,d.z)).normalized()
        across=out.cross(up)
        start=p(0)
        marks=[(p(t)+up*.059,.082,.088) for t in arc(tEnd,0.,10)]
        for t in (.17,.32,.47,.61,.749,.88,1.):
            x=.346*t*(1.392-.392*t)
            h=.059+curl*.715*t*(.192+.808*t)
            marks.append((start+out*x+up*h,.079-.047*t,.086-.053*t))
        pt=marks[-1][0]
        for u,v,r in ((.061,.084,.029),(.126,.172,.025),(.166,.215,.022),
                      (.189,.222,.021),(.224,.216,.019),(.271,.197,.016)):
            marks.append((pt+out*u+up*v,r,r))
        segments=[]
        for i,(o,w,h) in enumerate(marks):
            f=(marks[min(i+1,len(marks)-1)][0]-marks[max(0,i-1)][0]).normalized()
            lift=across.cross(f).normalized()
            segments.append([(o+across*(w*u)+lift*(h*v))[:] for u,v in
                            ((-.87,-1),(.87,-1),(1,-.78),(1,.72),(.61,1),(-.61,1),
                             (-1,.72),(-1,-.78))])
        shell.loft(segments,[self.tile,self.ridge,self.ridge,self.roll,self.round,
                             self.roll,self.ridge,self.ridge])

    def skin(self,upper):
        B=self.B
        W,D,G,L,tEnd,curl,eave,rise=((4.443,3.368,2.226,0.,.563,.507,9.983,1.689)
                  if upper else (5.891,4.629,3.117,1.898,1.,.702,7.942,.997))
        base,hips=Shell(),Shell()
        trim,roll,ante,end,wood=Shell(),Shell(),Shell(),Shell(),Shell()
        indices={}
        boundary={}
        def vertex(p,tone):
            key=tuple(round(d,6) for d in p)
            if key not in indices:
                indices[key]=base.line([p],tone)[0]
            return indices[key]
        def side(u,v,j):
            k=tuple(sorted((u[1],v[1])))
            if k in boundary:del boundary[k]
            else:boundary[k]=(u,v,j)
        t=arc(0,tEnd,7 if upper else 9)
        for k in (-1,1):
            for front in (False,True):
                def point(s,t):
                    tail=max(0.,(abs(s)-.44)/.56)
                    y=(eave+rise*t*(.538+.462*t)+curl*tail*tail*(.43+.57*tail)*
                       max(0.,1-t/tEnd)**2)
                    w=W+(G-W)*min(1,t/tEnd)
                    d=D+(L-D)*t
                    return V((k*s*w,y,k*d) if front else (k*w,y,-k*s*d))
                seq=t+arc(tEnd,1.,5)[1:] if front and upper else t
                right=V((k,0,0) if front else (0,0,-k))
                away=V((0,0,k) if front else (k,0,0))
                up=V((0,1,0))
                if front:
                    for u in (-1.,1.):
                        self.hip(hips,lambda f:point(u,f),point(u,0)-point(u,.126),curl,tEnd)
                nx=25 if front else 19
                lines=[]
                for s in arc(-1.,1.,nx):
                    line=[]
                    for f in seq:
                        p=point(s,f)
                        line.append((vertex(p-up*.145,.948),vertex(p-up*.009,.977)))
                    lines.append(line)
                for row,nextrow in zip(lines,lines[1:]):
                    for j in range(len(seq)-1):
                        square=(row[j],nextrow[j],nextrow[j+1],row[j+1])
                        # Planks span between successive rafters, following
                        # the adjacent edges of the sloping bed.
                        plank=[q[0] for q in square]
                        uv=[(V(base.v[q]).dot(right),V(base.v[q]).dot(away)) for q in plank]
                        base.face(plank,self.board,uv)
                        base.face([q[1] for q in square],self.tile)
                        for i in range(4):side(square[i-1],square[i],j)
                # The fascia follows a dense curve instead of a chord across
                # the corners. Grain U is true length at the strip centre.
                profile=[(-.096,-.271),(.008,-.271),(.041,-.253),(.043,-.213),
                         (.054,-.197),(.054,-.177),(.038,-.16),(.031,-.125),(-.096,-.114)]
                rim=[[(point(s,0)+away*d+up*h)[:] for d,h in profile] for s in arc(-1,1,nx)]
                grain(trim,rim,self.edge,.983)
                # Count from the image rhythm. Keep a narrow overlap at
                # each course and taper every run toward the upper ridge.
                count=(31 if upper else 41) if front else (23 if upper else 31)
                for i in range(count):
                    s=(i+.5)*2/count-1.
                    root=point(s,0)
                    into=(point(s,.043)-root).normalized()
                    tone=B.rng.uniform(.886,1.078)
                    bands=4 if front or not upper else 3
                    stop=(.981 if upper else 1.) if front else tEnd
                    cuts=[(0.,.07)]
                    for j in range(bands):
                        y=stop*(j+1)/bands
                        cuts.extend([(y-.025,.056),(y,.068 if j<bands-1 else .05)])
                    runs=[]
                    for f,r in cuts:
                        radius=r*(1-.474*(f/stop))
                        p=point(s,f)
                        runs.append([(p+right*(radius*a)+up*(radius*b))[:] for a,b in
                                   [(-.956,-.333),(-1.,.096),(-.681,.701),(.0,1.),
                                    (.681,.701),(1.,.096),(.956,-.333)]])
                    roll.loft(runs,self.roll,tone,soft=True)
                    center=root+up*.004
                    def roundel(depth,radius,n=10):
                        at=center-into*depth
                        return [(at+right*(radius*sin(j*2*pi/n))+up*(radius*cos(j*2*pi/n)))[:]
                                for j in range(n)]
                    ante.loft([roundel(.126,.076),roundel(.111,.086),roundel(-.073,.071)],
                              self.round,tone)
                    end.loft([roundel(.121,.05),roundel(.138,.052),roundel(.147,.037)],
                             self.deep,tone,soft=True)
                    av=[(-.042,-.316),(.042,-.316),(.051,-.305),(.051,-.109),
                        (-.051,-.109),(-.051,-.305)]
                    start=.008 if i%2==0 else .023
                    cuts=arc(start,stop,7 if stop>.7 else 5)
                    grain(wood,[[(point(s,f)+right*a+up*b)[:] for a,b in av] for f in cuts],
                          self.wood,tone)
        # An edge paired across a hip or at the ridge is interior. Stitch
        # only the unpaired perimeter and the two gable ends.
        for a,b,j in boundary.values():base.face((a[0],a[1],b[1],b[0]),self.ridge)
        col=9 if upper else 8
        B.put(col,base,'连续瓦面与望板','s')
        B.put(col,hips,'垂脊 · 四翼连尖','m')
        B.put(col,trim,'连檐 · 墨线','m')
        B.put(col,roll,'筒瓦 · 错层接覆','m')
        B.put(col,ante,'瓦当 · 圆额','d')
        B.put(col,wood,'椽头 · 衔檐至脊座','d')
        B.put(col,end,'瓦当 · 迎水乳钉','f')

    def framing(self):
        B=self.B
        plate,collars,block,braces=Shell(),Shell(),Shell(),Shell()
        # Lower girts bear on the fitted brackets at x=3.732 and z=3.016.
        # The high collar at z=1.898 supports the clerestory above it.
        for k in (-1,1):
            def along(s,z,y,r,w,h):
                timber(s,(-r,y,k*z),(r,y,k*z),w,h,self.beam)
            def across(s,x,y,r,w,h):
                timber(s,(k*x,y,-r),(k*x,y,r),w,h,self.beam)
            along(plate,3.016,8.061,3.911,.19,.25)
            across(plate,3.732,8.244,3.152,.229,.239)
            along(collars,1.898,8.358,3.884,.208,.261)
            across(collars,3.129,8.556,2.198,.215,.236)
            along(collars,1.898,8.731,3.207,.217,.215)
            # Clerestory head, concentric purlins and the high collar.
            across(plate,3.129,10.012,1.992,.196,.223)
            along(plate,1.898,10.161,3.267,.201,.243)
            across(collars,1.643,9.965,2.086,.236,.258)
            along(collars,1.021,10.61,2.202,.169,.224)
            across(collars,1.643,10.788,1.075,.198,.217)
            for j in (-1,1):
                x=j*1.643
                for d in (3.129,1.643):
                    for y0,y1,dia in ((8.726,8.853,.126),(9.753,10.089,.15)):
                        timber(block,(d*j,y0,k*1.898),(d*j,y1,k*1.898),dia,dia,self.wood)
                timber(braces,(x,10.039,k*1.547),(x,10.606,k*1.031),.157,.164,self.wood)
                timber(block,(x,10.021,k*1.021),(x,10.537,k*1.021),.171,.16,self.wood)
                # Short chamfered corbels stop against the purlins.
                timber(braces,(x,10.487,k*1.021),(x+.43*j,10.561,k*1.021),.139,.131,self.wood)
                timber(braces,(j*3.724,8.238,k*1.912),(j*3.214,8.566,k*1.912),
                       .16,.151,self.wood)
            timber(block,(1.643*k,10.86,0),(1.643*k,11.346,0),.166,.169,self.wood)
        timber(plate,(-2.206,11.301,0.),(2.206,11.301,0.),.189,.226,self.beam)
        B.put(8,plate,'承檩 · 联双檐','s')
        B.put(9,collars,'明间穿梁与中檩','m')
        B.put(9,block,'檩垫、童柱与斗口','m')
        B.put(9,braces,'斜撑 · 穿接','d')

    def gables(self):
        B=self.B
        cheeks,seat,edge,grille=Shell(),Shell(),Shell(),Shell()
        x=2.226
        half=3.368*(1.-.563)
        y=9.983+1.689*.563*(.538+.462*.563)
        top=11.672
        for k in (-1,1):
            # A vertical return under each upper bar closes the end above
            # the cropped hip. The open lozenges bridge the two sloped bars.
            g=k*x
            cheeks.loft([[(g+dx,h,z) for z,h in ((-half,y-.024),(0.,top-.027),
                             (half,y-.024),(half,y-.164),(-half,y-.164))]
                        for dx in (-.043,.043)],self.stone,.723)
            q=g-k*.059
            timber(seat,(q,y-.136,-half+.061),(q,y-.136,half-.061),.18,.147,self.beam)
            for sign in (-1,1):
                def point(t,dy):
                    return (g,y+(top-y)*t+dy,sign*half*(1.-t))
                for offset,w,h in ((.067,.179,.182),(.451,.138,.057)):
                    timber(edge,point(-.009,offset),point(1.006,offset),w,h,self.ridge,
                           chamfer=.004)
                for j in range(6):
                    for side in (-1,1):
                        p=point((j+.5)/6.,.302+.156*side)
                        for end in (j,j+1):
                            timber(grille,p,point(end/6.,.302),.036,.029,self.ridge,
                                   chamfer=.003)
        B.put(9,cheeks,'上檐 · 悬山山花','s')
        B.put(9,seat,'山面横枋','s')
        B.put(9,edge,'山面 · 两道压脊','m')
        B.put(9,grille,'山面 · 透菱','d')

    def crest(self):
        B=self.B
        body,diamond,keys=Shell(),Shell(),Shell()
        y=12.107
        def bar(a,b,low,high,w,material,source=body):
            source.block(a,b,low,high,-w,w,material)
        bar(-2.339,2.339,11.583,11.901,.1465,self.ridge)
        bar(-2.283,2.283,11.862,11.953,.104,self.ridge)
        bar(-2.286,2.286,12.284,12.347,.099,self.ridge)
        bar(-2.29,2.29,12.339,12.368,.113,self.round)
        def fret(x,t,dx,dy,w):
            a,b=[],[]
            for z in (-.033,.033):
                out=[(x+dx,t,z),(x,t+dy,z),(x-dx,t,z),(x,t-dy,z)]
                inside=[(x+(dx-w),t,z),(x,t+dy-w,z),(x-dx+w,t,z),(x,t-dy+w,z)]
                a.append(diamond.line(out))
                b.append(diamond.line(inside,.849))
                diamond.stitch(a[-1],b[-1],self.ridge)
            diamond.stitch(*a,self.ridge)
            diamond.stitch(*b,self.roll)
        for a,b,n in ((-.536,.536,7),(1.117,1.822,4),(-1.822,-1.117,4)):
            gap=(b-a)/n
            for i in range(n):
                for j in (-1,1):
                    fret(a+(i+.5)*gap,y+j*.084,.5*gap+.006,.097,.033)
        for k in (-1,1):
            bar(k*.52,k*1.131,y-.185,y+.183,.071,self.deep)
            bar(k*.581,k*1.079,y-.139,y+.137,.083,self.stone)
            bar(k*1.812,k*2.213,y-.204,y+.178,.089,self.ridge)
            # Three returning square keys, the tallest at the tip.
            for i,(x,h,w) in enumerate(((1.856,12.364,.103),(2.031,12.462,.12),(2.218,12.544,.131))):
                x*=k
                depth=.067+.017*i
                bar(x-w,x+w,h-w,h-w+.048,depth,self.ridge,keys)
                bar(x-w,x+w,h+w-.048,h+w,depth,self.ridge,keys)
                for sign in (-1,1):
                    xc=x+sign*(w-.024)
                    bar(xc-.024,xc+.024,h-w+.041,h+w-.041,depth,self.ridge,keys)
        B.put(10,body,'嵌双石 · 脊座','m',.185,.006)
        B.put(10,diamond,'两层菱格 · 透空','m',.214)
        B.put(10,keys,'三重卷末','m',.316,.005)
        camera(B.cols[7],'脊心 · 透雕',(.713,12.412,-3.718),(.02,12.144,0.),35)
        camera(B.cols[7],'檐口 · 仰视',(-4.72,6.61,-7.19),(-4.4,8.1,-3.52),44)


def tiles(B):
    roof=Canopy(B)
    for upper in (False,True):roof.skin(upper)
    roof.framing()
    roof.gables()
    roof.crest()

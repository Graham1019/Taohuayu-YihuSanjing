"""The single hump, T-branch and low, open rails opposite Xiying.

Station arithmetic is in the horizontal coordinates of the bridge. All
sections of the strip are solid. A short amber lens presses up against
a return in the underside of the worn handrail, between two bronze lips.
"""
from mathutils import Vector as V
from stonework import Shell,finish,group,camera

def palette(B):
    B.zpost=B.w-.108
    B.stone=finish('长桥 · 湿灰','73736b')
    B.vault=finish('长桥 · 券石腹','978b7a',.854,4,60)
    B.face=finish('长桥 · 水磨券石','847763',.82,4,59)
    B.course=finish('长桥 · 侧砌面','7c7465',.81,4,58)
    B.bond=finish('长桥 · 花砌','746e63')
    B.kerb=finish('长桥 · 挑边','77776f')
    B.slab=finish('长桥 · 短横踏面','7d7b73',.75,4,64+B.w)
    B.rail=finish('长桥 · 长横石','696960',.71,4,-71)
    B.pier=finish('长桥 · 暗柱','53544f')
    B.lip=finish('长桥 · 压条','5c5648',.501,9)
    B.box=finish('长桥 · 挂片','463c36',.54,9)
    B.glass=finish('长桥 · 灯片','ebbc72',.48,12)
    B.flags=finish('长桥 · 细磨石板','717269',.812,4,-72)
    B.stain=finish('长桥 · 湿边','535742',.94,4)
    B.wings=group(B.scene.collection,'09 · 长桥 · 桥折与夕影亭岔口',5)
    B.studio.name='06 · 灯槽与握边'
    B.preview.name='07 · 柱与水脚'


def normal(d):
    return V((-d.y,d.x))


def ring(stone,p,u,rows,mat,tone,bevel=.007):
    v=normal(u)
    def section(y,s,t):
        a=s/2
        b=t/2
        d=min(a,b,bevel)
        pts=((-a+d,-b),(a-d,-b),(a,-b+d),(a,b-d),(a-d,b),(-a+d,b),(-a,b-d),(-a,-b+d))
        return [(f.x,y,f.y) for f in (p+u*i+v*j for i,j in pts)]
    stone.loft([section(*r) for r in rows],mat,tone)


def beam(batch,p,q,y,t,outline,mat,tone=1.,a=0.,b=0.):
    u=(q-p).normalized()
    v=normal(u)
    grade=(t-y)/(q-p).length
    def section(at,Y):
        return [(at.x+v.x*x,Y+z,at.y+v.y*x) for x,z in outline]
    batch.loft([section(p+u*a,y+a*grade),section(q-u*b,t-b*grade)],mat,tone)


class Boardwalk:
    def __init__(self,B):
        self.B=B
        self.y=B.s.grade
        self.mullions,self.bases,self.hands=Shell(),Shell(),Shell()
        self.lights,self.cases,self.sockets,self.screws=Shell(),Shell(),Shell(),Shell()
        self.deck,self.tiles,self.ribs=Shell(),Shell(),Shell()
        self.foot,self.water,self.support=Shell(),Shell(),Shell()

    def post(self,p,u,y,w,cap):
        B=self.B
        v=B.rng.uniform(.921,1.052)
        r=cap+y
        ring(self.mullions,p,u,[(y-.24,w,w),(r-.016,w,w),(r,w-.029,w-.029)],B.rail,v)
        collar=w+.025
        ring(self.bases,p,u,[(y-.26,collar,collar),(y+.068,collar,collar),
             (y+.089,w+.006,w+.006)],B.stone,v*.939)
        # The side catch has its own narrow sun edge.
        ring(self.sockets,p,u,[(r-.076,w+.004,w+.004),(r-.066,w+.006,w+.006)],
             B.pier,v,.009)

    def section(self,p,q,y,t):
        B=self.B
        # 0.435 to the lens at the inner face. The two slim lower returns
        # enclose a true rebate. No bottom bar obscures the opening.
        shape=[(-.081,.453),(-.062,.453),(-.062,.487),(.062,.487),(.062,.453),
               (.081,.453),(.081,.527),(.085,.566),(.085,.597),(.073,.609),
               (-.073,.609),(-.085,.597),(-.085,.566),(-.081,.527)]
        beam(self.hands,p,q,y,t,shape,B.rail,B.rng.uniform(.953,1.047),.042,.042)
        # Glass face bevel drops just below the shoulder. A non-luminous
        # seal at both ends leaves a visible joint at the column.
        case=[(-.06,.455),(-.048,.455),(-.048,.467),(.048,.467),(.048,.455),
              (.06,.455),(.06,.49),(-.06,.49)]
        beam(self.cases,p,q,y,t,case,B.box,.91,.093,.093)
        lens=[(-.046,.435),(.046,.435),(.055,.442),(.055,.469),(-.055,.469),(-.055,.442)]
        beam(self.lights,p,q,y,t,lens,B.glass,B.rng.uniform(.917,1.007),.148,.148)
        for end in (-1,1):
            reach=(q-p).length
            margins=(.084,reach-.158) if end<0 else (reach-.158,.084)
            beam(self.sockets,p,q,y,t,[(-.059,.431),(.059,.431),(.063,.441),
                (.063,.491),(-.063,.491),(-.063,.441)],B.lip,.912,*margins)
            u=(q-p).normalized()
            at=.135 if end<0 else reach-.135
            z=y+.432+(t-y)*at/reach
            for k in (-1,1):
                ring(self.screws,p+u*at+normal(u)*(.036*k),u,
                     [(z-.004,.011,.011),(z,.014,.014)],B.box,1.06,.0034)

    def guard(self,p,q,first,last,n):
        u=(q-p).normalized()
        for j in range(n+1):
            m=p.lerp(q,j/n)
            if (first or j) and (last or j<n):
                edge=j in (0,n)
                self.post(m,u,self.y,.226 if edge else .195,.668 if edge else .644)
            if j<n:self.section(m,p.lerp(q,(j+1)/n),self.y,self.y)

    def slab(self,l,r,s,t):
        B,y=self.B,self.y
        length=((l+r)-(s+t)).length*.5
        n=max(1,round(length/.752))
        def room(start,end,h,rim=0.):
            u=l.lerp(s,start)
            v=r.lerp(t,start)
            z=l.lerp(s,end)
            w=r.lerp(t,end)
            return [(q.x,y+h,q.y) for q in (u.lerp(v,rim),u.lerp(v,1-rim),
                                             z.lerp(w,1-rim),z.lerp(w,rim))]
        self.deck.loft([room(0.,1.,dy) for dy in (-.264,-.003)],B.pier)
        for j in range(n):
            rows=self.tiles.loft([room((j+a)/n,(j+1-a)/n,h,r) for a,h,r in
                     [(.006,-.012,0.),(.006,.003,0.),(.012,.008,.002)]],
                     B.flags,B.rng.uniform(.937,1.049))
            # Local transverse metres for the oblique light falloff, even
            # on the short T-arm where world-x is almost perpendicular.
            face=rows[-1]
            uv={}
            for a,b,along in ((face[0],face[1],j+.012),(face[3],face[2],j+.988)):
                w=(V(self.tiles.v[b])-V(self.tiles.v[a])).length*.5
                uv[a]=(along*length/n,-w)
                uv[b]=(along*length/n,w)
            self.tiles.uv[-1]=uv
        for a,b in ((l,s),(t,r)):
            beam(self.ribs,a,b,y,y,[(-.025,-.109),(.024,-.109),(.024,-.022),
                (.016,-.008),(-.025,-.008)],B.stone)
            beam(self.ribs,a,b,y,y,[(-.023,-.214),(.026,-.214),(.028,-.192),
                (.023,-.184),(-.023,-.184)],B.pier)

    def pier(self,p,u,w):
        B,y=self.B,self.y
        v=normal(u)
        beam(self.support,p-v*(w-.034),p+v*(w-.034),y,y,
             [(-.15,-.248),(.15,-.248),(.15,-.376),(.117,-.413),
              (-.117,-.413),(-.15,-.376)],B.pier)
        for k in (-1,1):
            f=p+v*k*(w-.24)
            shade=B.rng.uniform(.881,1.034)
            ring(self.foot,f,u,[(-.34,.281,.314),(.181,.255,.306),(y-.357,.251,.281)],
                 B.pier,shade,.014)
            ring(self.water,f,u,[(y-.52,.26,.296),(y-.483,.322,.343),(y-.375,.322,.343)],
                 B.stone,shade*.968,.014)
            m=B.rng.uniform(.113,.206)
            ring(self.water,f,u,[(-.227,.297,.341),(m-.071,.294,.339),(m,.266,.319)],
                 B.stain,shade,.012)

    def arch(self):
        B=self.B
        for k in (-1,1):
            z=k*B.zpost
            for j,x in enumerate(B.cols_x):
                p=V((x,z))
                y=B.deck(x)
                end=j in (0,len(B.cols_x)-1)
                self.post(p,V((1.,0.)),y,.222 if end else .198,.668 if end else .65)
                if j<len(B.cols_x)-1:
                    q=V((B.cols_x[j+1],z))
                    self.section(p,q,y,B.deck(q.x))

    def straights(self):
        # Same T and mitres as the collision path in GardenWalk.inl. Keep
        # the missing handrail on the approach so the pavilion remains open.
        B=self.B
        axis=V(B.s.unit)
        def at(x,z):
            p=V((x-B.s.center[0],z-B.s.center[1]))
            return V((axis.dot(p),normal(axis).dot(p)))
        path=[at(501.97,1023.81),at(497.09,1036.17),at(498.42,1044.09),at(500.63,1051.48),
              at(503.72,1053.36),at(506.56,1056.84),at(499.64,1070.51),
              V((-B.half,0.)),V((B.half,0.)),at(512.9,1100.95),
              at(512.23,1106.83),at(510.87,1109.71),at(508.74,1125.13),at(510.98,1126.77)]
        widths=[2.574]*6+[2.655,2.698,2.698,2.684]+[2.586]*4
        last=len(path)-1
        U=[(b-a).normalized() for a,b in zip(path,path[1:])]
        def turn(i):
            u=U[max(0,i-1)]
            v=U[min(i,last-1)]
            return normal(u+v)/(1+u.dot(v))
        origin=at(491.366,1035.527)
        u=(path[1]-origin).normalized()
        v=normal(u)
        def branch(sign,d):
            tangent=U[0 if sign<0 else 1]
            p=path[1]+normal(tangent)*(widths[1]*.5-d)
            return p+tangent*((sign*(1.182-d)-(p-origin).dot(v))/tangent.dot(v))
        front=origin+u*4.071
        self.slab(front-v*1.182,front+v*1.182,branch(-1,0),branch(1,0))
        for k in (-1,1):
            self.guard(origin+u*4.04+v*k*1.074,branch(k,.108),True,False,1)
        for i,(a,b) in enumerate(zip(path,path[1:])):
            if i==7:continue
            x,z=turn(i),turn(i+1)
            w0,w1=widths[i]*.5,widths[i+1]*.5
            def side(k,d):
                p=a+x*(k*(w0-d))
                q=b+z*(k*(w1-d))
                if k>0:
                    if i==0:q=branch(-1,d)
                    if i==1:p=branch(1,d)
                return p,q
            l,s=side(-1,0)
            r,t=side(1,0)
            self.slab(l,r,s,t)
            n=max(1,round((b-a).length/2.082))
            for k in (-1,1):
                p,q=side(k,.108)
                self.guard(p,q,i!=8,i==last-1 or (i==0 and k>0),n)
            for j in range(n):
                if i==8 and j==0:continue
                self.pier(a.lerp(b,j/n),-normal(x).normalized() if j==0 else U[i],
                          w0+(w1-w0)*j/n)

    def save(self):
        B=self.B
        B.put(B.preview,self.mullions,'长栏 · 立柱斜切','s',gn=.391)
        B.put(B.preview,self.bases,'柱脚 · 低收','m',gn=.438)
        B.put(B.studio,self.hands,'长栏 · 挖槽握边','s',gn=.479)
        B.put(B.studio,self.cases,'双排收边 · 回钩','m')
        B.put(B.studio,self.lights,'夕照 · 半藏式灯片','m')
        B.put(B.studio,self.sockets,'铜壳 · 两端收口','f',gn=.17)
        B.put(B.studio,self.screws,'灯夹 · 铜螺钉','f')
        B.put(B.wings,self.deck,'折桥 · 长梁与斜接','s')
        B.put(B.wings,self.tiles,'横石铺面 · 全桥','m',gn=.27)
        B.put(B.wings,self.ribs,'梁面 · 滴水挑边','d')
        B.put(B.preview,self.foot,'水柱 · 入水','s',gn=.411)
        B.put(B.preview,self.water,'水脚 · 柱身脱缝','d',gn=.541)
        B.put(B.preview,self.support,'承梁 · 抹角','m',gn=.36)
        camera(B.guide,'灯槽 · 水上回望',(-7.68,1.101,-2.10),(-7.57,1.361,-1.301),28)
        camera(B.guide,'长桥 · 曲折全景',(-26,22.,34.),(-28,1.,-1.4),51)


def rail(B):
    deck=Boardwalk(B)
    deck.arch()
    deck.straights()
    deck.save()

"""Open rowing punt, raised floor, rubbed gunwales and two different painters.
X is forward. -X is tied to the buoy. Z=0 is the mean lake, not the keel.
Deck heights and this particular frame structure are workshop estimates from T08.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
from woodshop import profile
def mat(n,c,p,r=.58):return coat(n,c,19,p,r)
tar=mat('护底 · 柏油',0x322829,6,.34)
tar2=mat('接缝 · 桐油麻丝',0x241f1c,6)
oak=[mat('桐油杉板 '+str(i+1),c,6) for i,c in enumerate((0x50372a,0x744432,0x85412e,0x955338,0x954329))]
black=mat('乌木护舷',0x3a2925,7,.31)
beech=mat('榉木 · 日晒面',0x996548,7,.39)
rub=mat('磨亮的舷口',0xac7950,7,.4)
rib=mat('肋材 · 榆',0x704227,8)
deck=tuple(mat('底板 '+str(i),a,10) for i,a in enumerate((0x925638,0x7a452f,0x874d34,0x834c31)))
beam=mat('座面 · 梓木',0xa36037,8,.48)
hemp=mat('系索 · 捻麻',0xb28c60,9,.87)
straw=mat('系索 · 捻股',0xd0a877,9,.82)
patina=mat('锻铁 · 褐锈',0x514137,12,.32)
brass=mat('销钉 · 铜',0xa27844,12,.22)
washer=mat('埋头座 · 暗铜',0x544134,12,.41)
ochre=mat('桨叶 · 榉木',0xb87437,8)
handle=mat('桨柄',0xc89b61,8,.42)
pitch=mat('嵌条 · 深漆',0x432622,13)
string=mat('嵌条 · 木芯',0xb78955,13)
oil=mat('船尾立板',0x87402c,6,.57)
red=mat('桩头 · 防磨',0x8e2c22,7,.41)
def width(u):
    return .564-.354*u*u-.096*u**4-.015*u*(1.-u*u)
def top(u):return .274+.071*u*u+.088*u**4+.015*u
def bottom(u):return -.151+.079*u*u
def base(u):return .0915+.009*u*u+.029*u**4
def point(u,side,t,v=0,extra=0):
    return V(((2.754+.126*t)*u,side*(width(u)*(.587+t*(.708-.295*t))+v),
              bottom(u)+(top(u)-bottom(u))*t+extra))
def side_at(u,h):
    return (h-bottom(u))/(top(u)-bottom(u))
def sample(n):return [i*2/n-1 for i in range(n+1)]
class Yards:
    def __init__(self,p,level):
        self.root=p
        self.level=level
        self.hi=level==0
        self.mid=level==1
        self.full=level<2
        self.n=[38,22,12][level]
        self.stations=sample(self.n)
        self.g=group(['01 · 靠船 · 拆件','02 · 水面 · 中距','03 · 远处轮廓'][level])
        self.code='lakeside/punt-'+str(level)
    def put(self,c,name,key=None):
        if not c.polygons:return
        obj=c.make(name,key or self.code,self.g,parent=self.root,angle=53)
        return hide_proxies(obj,self.level!=0)
    def shell(self):
        hull=Clay()
        high=self.hi
        planks=5 if self.full else 2
        # A cross-section through each plank. The lower chine and stem follow
        # separate loci. Caulking lies below the planed, rounded shoulders.
        for side in (-1,1):
            sign=side*Y
            for j in range(planks):
                rings=[]
                for u in self.stations:
                    lo=(j-.014)/planks
                    hi=(j+1+.009)/planks
                    lip=.0027 if j and high else 0.
                    if high:
                        contour=[(-.029,.004),(-.005,0.),(-.001,.031),(lip,.112),
                                 (lip,.937),(-.002,.972),(-.008,.997),(-.029,.996)]
                    else:contour=[(-.028,0.),(0.,0.),(0.,1.),(-.028,1.)]
                    row=[point(u,side,lo+(hi-lo)*h,w) for w,h in contour]
                    rings.append(row if side>0 else row[::-1])
                hull.sweep(rings,oak[j] if self.full else oak[j*3],tex=(.479*j+side,.123*j))
                if high and j:
                    seam=[point(u,side,j/planks,-.0038) for u in self.stations]
                    hull.twig(seam,.00337,tar2,4)
            if self.full:
                # Rub rail, blonde wood exposed only on the arris, not white paint.
                for h,w,b,off,z,e,coat in [
                    (.053,.076,.007,-.011,.007,1,black),
                    (.014,.062,.003,-.012,.037,1,beech),
                    (.009,.008,.0018,.027,-.009,1,rub),
                    (.02,.027,.003,.007,-.055,1,pitch),
                    (.007,.009,.001,.021,-.054,0,string)]:
                    if not high and not e:continue
                    rings=[]
                    for u in self.stations:
                        p=point(u,side,1,off,z)
                        rings.append([p+a*Y+c*Z for a,c in profile(w,h,b if high else 0)])
                    hull.sweep(rings,coat,tex=(.147+side+h,.626+z))
            else:
                rings=[[point(u,side,1,-.012)+Y*a+Z*(c+.011)
                       for a,c in profile(.081,.063)] for u in self.stations]
                hull.sweep(rings,black)
        keel=[]
        for u in self.stations:
            t=point(u,1,0,-.013)
            keel.append([V((t.x,a*t.y,t.z+b)) for a,b in [(-1,-.008),(1,-.008),(1,.034),(-1,.034)]])
        hull.sweep(keel,tar)
        if self.full:
            line=[[point(u,1,0)+Y*(a-point(u,1,0).y)+Z*(b-.019) for a,b in profile(.056,.032,.004)] for u in self.stations]
            hull.sweep(line,tar2)
        for sign in [-1,1]:
            end=[]
            # Fore and aft closures are raked. The far LOD keeps solid ends.
            for i in range(planks+1):
                t=i/planks
                a=point(sign,1,t,-.009)
                end.append([V((a.x+x,y*a.y,a.z)) for x,y in [(-.022,-1),(.022,-1),(.022,1),(-.022,1)]])
            hull.sweep(end,oil)
        self.put(hull,'A · 舷板、船底与前后封板')
    def deck(self):
        pan,c=Clay(),Clay()
        for sign in (-1,1):
            p=point(sign,1,1)
            c.beam(p-2*Y*p.y,p,.069,.071,black,edge=.008 if self.full else 0,across=-X)
            if self.full:
                c.twig([point(sign,1,t)-Y*point(sign,1,t).y for t in (0,.64,1.064)],[.051,.044,.043],tar,9)
                for a in (-1,1):
                    for y in ([.013,.066] if self.hi else [.034]):
                        v=point(sign,a,1,-y)+Z*.034
                        c.spin([(.009,-.004),(.011,.001),(.007,.0038)],patina,7 if self.hi else 5,origin=v)
            # Breakwater planks on the last 430 mm. They carry the mooring post.
            nn=5 if self.hi else 1
            for k in range(nn):
                yrs=[]
                for u in [sign*(.824+.176*k/nn)+sign*.00032,sign*(.824+.176*(k+1)/nn)]:
                    o=point(u,1,1,-.021,-.017)
                    yrs.append([V((o.x,y*o.y,o.z+h)) for y,h in [(-1,-.025),(1,-.025),(1,.009),(-1,.009)]])
                c.sweep(yrs[::sign],beech if k%2==0 else rib,tex=(.2*k,.15*k))
            q=X*sign*2.589
            c.spin([(.046,.258),(.035,.38),(.035,.491),(.049,.498),(.048,.517),(.034,.525)],black,14 if self.hi else 7,origin=q)
            if self.full:
                c.spin([(.036,.392),(.049,.395),(.046,.404),(.035,.406)],patina,12,origin=q)
                c.spin([(.027,.524),(.028,.526),(.022,.528)],brass,11,origin=q)
            if self.hi:
                for s in (-1,1):
                    foot=q+Y*.09*s
                    c.beam(foot+Z*.351,foot+Z*.393,.047,.044,patina,edge=.005)
            if self.full:
                # Four edges around an open bronze eye below the end cap.
                hole=V((sign*2.895,0,.306+.014*sign))
                ring=[hole+sign*.058*X+.036*(Y*cos(tau*j/18)+Z*sin(tau*j/18))
                      for j in range(19)]
                c.twig(ring,.007,patina,7,caps=0)
                c.spin([(.029,-.044),(.03,.023),(.021,.033),(.014,.065)],patina,12,
                       origin=hole+Z*.033,axis=sign*X,u=Y)
                if self.hi:
                    c.spin([(.028,.016),(.032,.017),(.033,.021),(.032,.024),(.026,.026)],brass,12,
                               origin=hole+Z*.033,axis=sign*X,u=Y,cyclic=True)
        self.put(c,'B · 艏艉、封水板、缆柱')
        count=[24,16,1][self.level]
        for j in range(count):
            pl=[]
            num=self.n if not self.full else 1
            for u in [((j+q/num)/count*2-1)*.985 for q in range(num+1)]:
                centre=point(u,1,side_at(u,base(u)),-.015)
                gap=0 if not self.hi else (.0016 if u<((j+.5)/count*2-1)*.985 else -.0016)
                # Grain crosses the boat on deck planks. Keep a lower layer
                # above the maximum heave, even underneath the board gaps.
                pl.append([V((centre.x+gap,centre.y*y,centre.z+h)) for y,h in [(-1,-.013),(1,-.013),(1,0),(-1,0)]])
            # Use the cross-beam direction as the long grain; the earlier
            # two-section sweep ran the timber fibres fore and aft.
            if self.full:
                a,b=pl
                pl=[[a[j],b[j],b[k],a[k]] for j,k in ((0,3),(1,2))]
            pan.sweep([row[::-1] for row in pl] if self.full else pl,deck[(j*13+j//5)%4],tex=(.13*j,.29*j))
        if self.hi:
            under=[]
            for u in self.stations:
                p=point(u,1,side_at(u,base(u)),-.01)
                under.append([V((p.x,p.y*y,p.z+h)) for y,h in [(-1,-.027),(1,-.027),(1,-.016),(-1,-.016)]])
            pan.sweep(under,tar2)
        self.put(pan,'C · 横铺底板与舱底')
        c=Clay()
        for u in (-.742,-.311,.319,.721):
            height=top(u)-.083
            pl=[]
            for d,h in profile(.23,.039,.006 if self.full else 0):
                k=u+d/2.82
                w=width(k)*.93
                pl.append([V((2.82*u+d,e*w,height+h)) for e in (-1,1)])
            c.sweep([list(x)[::-1] for x in zip(*pl)],beam,tex=(.897*u,.41))
            if self.full:
                w=.79*width(u)
                c.beam((2.82*u,-w,height-.028),(2.82*u,w,height-.028),.124,.024,rib,edge=.004)
                for side in (-1,1):
                    o=V((2.82*u,side*w,0))
                    c.beam(o+Z*base(u),o+Z*(height-.022),.079,.041,rib,edge=.003)
                    if self.hi:
                        for t in (-.036,.036):
                            c.spin([(.007,-.0035),(.009,.001),(.006,.002)],washer,9,origin=o+Z*(height+.019)+X*t)
        if self.full:
            for side in (-1,1):
                for u in sample(12)[1:-1]:
                    t=side_at(u,base(u)-.01)
                    rows=[]
                    count=5 if self.hi else 1
                    for j in range(count+1):
                        a=t+(1.-t)*j/count
                        p=point(u,side,a,-.041)
                        rows.append([p+x*X+y*Y for x,y in profile(.038,.036,.003 if self.hi else 0.)])
                    c.sweep(rows,rib)
                    if self.hi:
                        y=point(u,side,1,-.011,.043)
                        c.spin([(.008,-.005),(.01,.001),(.007,.0036)],washer,8,origin=y)
                        for j in (3,4):
                            y=point(u,side,(j+.62)/5,.0019)
                            c.spin([(.009,-.005),(.009,.001),(.007,.003)],patina,7,origin=y,axis=side*Y)
        self.put(c,'D · 横座、肋骨、铆钉')
    def hemp(self):
        c=Clay()
        if self.hi:
            path=[]
            for j in range(58):
                t=j/57
                a=tau*(2.79*t+.71)
                path.append(V((-2.589+.044*cos(a),.044*sin(a),.429+.046*t)))
            c.twig(path,.0094,hemp,7)
        elif self.full:c.spin([(.045,.424),(.045,.484)],hemp,9,origin=-X*2.589)
        # The centre groove pinches the painter, the free loop is dark and
        # never a floating string. The longer island run is an X extension
        # past the rubbing strip applied in the survey adapter.
        track=[V((-2.633 if self.full else -2.614,0,.475)),V((-2.712,.004,.486)),
               V((-2.822,.009,.49)),V((-2.878,.01,.489))]
        if self.full:
            guide=Clay()
            for side in (-1,1):
                a=V((-2.874,.01+side*.022,.434))
                guide.beam(a,a+.063*Z,.042,.023,patina,edge=.004)
                guide.spin([(.016,.055),(.017,.065),(.014,.069)],brass,8,origin=a)
            guide.beam(( -2.874,-.024,.465 ),( -2.874,.044,.465 ),.047,.029,patina,edge=.004)
            self.put(guide,'E · 导缆口')
        n=[18,8,3][self.level]
        for j in range(1,n+1):
            f=j/n
            track.append(V((-2.878-.713*f,.01*(1.-f),.489-.248*f-.197*f*(1.-f))))
        c.twig(track,.0104,hemp,8 if self.hi else 5)
        if self.hi:
            # Helical ridges are real on the first and last inches.
            for x,side in ((0,1),(1,-1)):
                seg=(track[0],track[1]) if not x else (track[-3],track[-1])
                v=(seg[1]-seg[0]).normalized()
                o=Y.cross(v).normalized()
                loop=[]
                for i in range(33):
                    u=i/32
                    a=tau*(4.1*u+.25)
                    loop.append(seg[0].lerp(seg[1],u)+.0104*(cos(a)*o+sin(a)*Y*side))
                c.twig(loop,.0017,straw,5)
        self.put(c,'F · 系缆与捻股')
    def oar(self):
        c=Clay()
        # Blade, spar and twine. Rest on two separate cross seats.
        # Stem aft can be used as a steering sweep on a small open punt.
        def spar(x):return V((x,-.18+.044*x,.241+.008*x))
        axis=(spar(1)-spar(0)).normalized()
        ro=axis.cross(Y).normalized()
        n=[14,8,5][self.level]
        c.spin([(.027,-1.644,black),(.038,-1.613,black),(.041,-1.58),(.026,-1.547),
                (.023,-1.274),(.024,.996),(.029,1.344),(.014,1.803)],handle,n,origin=spar(0),axis=axis,u=Y)
        sections=[]
        for x,w,d in [(1.042,.016,.015),(1.174,.059,.015),(1.569,.092,.014),
                      (1.835,.109,.011),(1.929,.093,.0085)]:
            sections.append([spar(x)+a*Y*w+b*ro*d for a,b in
                      [(-1,-.27),(-.18,-.94),(0,-1),(.18,-.94),(1,-.27),
                       (1,.27),(.16,.945),(0,1),(-.16,.945),(-1,.27)]])
        c.sweep(sections,ochre,soft=True)
        for x in (-1.36,.956):
            if self.hi:
                path=[]
                for i in range(97):
                    a=i*tau/12
                    path.append(spar(x+.074*i/96)+.026*(Y*cos(a)+ro*sin(a)))
                c.twig(path,.0046,hemp,5)
            else:c.spin([(.029,x),(.029,x+.082)],hemp,7,origin=spar(0),axis=axis,u=Y)
        c.beam(spar(1.915)-Y*.095,spar(1.915)+Y*.095,.029,.023,black,edge=.003)
        # A loose coil and a small thimble on its tail.
        loop=[]
        m=99 if self.hi else 50
        for j in range(m+1):
            t=j/m
            a=tau*4.46*t
            r=.069+.11*t+.004*sin(2*a)
            loop.append(V((.283+cos(a)*r,.198+sin(a)*r,.103+.0015*cos(3*a)+.002*t)))
        c.twig(loop,.0116,hemp,n if self.hi else 4)
        v=loop[-1]
        c.twig([v,v+V((-.019,-.053,.013)),v+V((.036,-.112,.022)),v+V((.148,-.21,.028)),v+V((.233,-.218,.001))],.012,straw,7)
        self.put(c,'G · 梢桨与盘索','lakeside/sweep-'+str(self.level))
    def execute(self):
        self.shell()
        self.deck()
        self.hemp()
        if self.full:self.oar()
def manufacture(folder):
    new_file('双峰 · 系舟')
    p=datum('横倾轴与静水面',group('00 · 舟首为 +X'))
    p['uncertainty']='T08 没有明确船厂或停泊编号。保留两组实机系泊点，肋骨、油色、磨痕和船体说明是推定。'
    p['painter']='-X 3.591 m 至浮眼。湖心亭组系索加长 480 mm，缆端静止。'
    for level in range(3):Yards(p,level).execute()
    save_file(folder/'TwinPeaksPunt.blend',(4.816,-6.441,3.82),(-.12,0,.195),44)
if __name__=='__main__':manufacture(workspace())

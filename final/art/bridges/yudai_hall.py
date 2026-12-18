"""Eight columns, mortises and open screens on the original Yudai deck."""
from math import sin,cos,pi
from stonework import Shell,finish,group,camera
from yudai_roof import grain,timber

POSTS=(-3.732,-1.872,1.872,3.732)


class Hall:
    def __init__(self,B):
        self.B=B
        B.cols.extend((group(B.scene.collection,'12 · 朱柱、青灰石础与阑额',5),
                       group(B.scene.collection,'13 · 花牙与透窗',3)))
        self.red=finish('朱髹 · 迎水面','803e2e',.637,5)
        self.beam=finish('阑额 · 栗棕','693627',.703,5)
        self.deep=finish('花牙 · 阴红','572d24',.746,5)
        self.edge=finish('漆线 · 磨边','924f36',.627,5)
        self.post=Shell()
        self.base=Shell()
        self.main=Shell()
        self.foot=Shell()
        self.join=Shell()
        self.block=Shell()
        self.arm=Shell()
        self.keys=Shell()
        self.screen=Shell()

    def column(self,x,k):
        z=k*3.016
        def ring(rows,n):
            return [[(x+r*cos(j*2*pi/n),y,z+r*sin(j*2*pi/n)) for j in range(n)] for y,r in rows]
        # Rounded socle, neck and a small reverse fillet under the timber.
        self.base.loft(ring(((4.448,.227),(4.504,.24),(4.532,.237),(4.558,.219),
                             (4.581,.2),(4.617,.219),(4.637,.228),(4.681,.216),
                             (4.706,.179),(4.715,.177)),20),self.B.pad,.956,soft=True)
        self.foot.loft(ring(((4.616,.209),(4.624,.23),(4.632,.231),(4.638,.216)),24),
                       self.B.light,.934,soft=True)
        grain(self.post,ring(((4.687,.162),(5.067,.16),(7.812,.144)),18),
              self.red,self.B.rng.uniform(.951,1.039),soft=True)
        # Collars and the two cheek shoulders join beneath the bearing.
        for h,r,d in ((4.747,.166,.043),(7.613,.153,.035)):
            self.foot.loft(ring(((h-d,r-.011),(h-d+.008,r),(h+d-.008,r),(h+d,r-.009)),18),
                           self.beam,.862,soft=True)
        self.block.shaft(x,z,[(7.533,.282,.283),(7.636,.354,.348),
                              (7.692,.358,.354)],self.beam,corner=.026)
        timber(self.block,(x-.417,7.84,z),(x+.417,7.84,z),.16,.126,self.red)
        timber(self.block,(x,7.839,z-k*.311),(x,7.839,z+k*.521),.165,.138,self.beam)
        for s in (-1,1):
            timber(self.arm,(x,7.581,z),(x+s*.359,7.814,z),.14,.109,self.red)
            self.arm.shaft(x+s*.341,z,[(7.836,.139,.192),(7.915,.189,.206),
                                       (7.981,.188,.219)],self.edge,corner=.014)
        # The outward bracket is housed in the transverse block. Its
        # rounded lower return is cut across the short grain.
        outline=((-0.021,7.634),(.283,7.734),(.344,7.807),(.461,7.854),(.523,7.862),
                 (.581,7.896),(.602,7.957),(.573,7.976),(.318,7.906),(-.021,7.735))
        for offset in (-.061,.061):
            points=[(x+offset,y,z+k*w) for w,y in outline]
            line=self.arm.line(points)
            self.arm.face(line,self.beam,[(w,y) for w,y in outline])
            if offset<0:prev=line
            else:self.arm.stitch(prev,line,self.beam)

    def lattice(self,origin,k,z,span,n,side=False,high=False):
        # The lower rail includes a second inward turn. The shorter pattern
        # above leaves more of the sky visible through both window layers.
        sh=self.screen if high else self.keys
        def at(x,y,t):
            return (k*(z+t),y,origin+x) if side else (origin+x,y,k*(z+t))
        def bar(y,h,d,mat,offset=0.):
            timber(sh,at(-span*.5,y,offset),at(span*.5,y,offset),d,h,mat,chamfer=.003)
        def hook(x,y,rx,ry,u,w):
            # One closed return. Keep its corners physically connected,
            # including the narrow arm turning back behind the crossbar.
            d=.013
            a=[(-d,-d),(d,-d),(d,ry-d),(rx,ry-d),(rx,ry+d),(-d,ry+d)]
            if high:a[-1:]=[(d,ry+d),(d,ry+.066),(-d,ry+.066)]
            o=.006 if w>0 else -.006
            rings=[]
            for t in (-.02,.02):
                pts=[at(x+u*xx,y+w*yy,t+o) for xx,yy in a]
                edge=sh.line(pts)
                sh.face(edge,self.deep,[(v,b) for b,v in a])
                rings.append(edge)
            sh.stitch(*rings,self.deep)
        gap=span/n
        if high:
            bar(9.392,.023,.051,self.beam)
        else:
            bar(7.216,.037,.056,self.beam)
            bar(7.408,.025,.043,self.deep,-.012)
            bar(7.573,.076,.096,self.beam)
        for j in range(n):
            x=((j+.5)/n-.5)*span
            for s in (-1,1):
                if high:
                    hook(x+s*.266*gap,9.39+s*.287,.184*gap,.233,s,-s)
                else:
                    hook(x+s*.31*gap,7.216,.148*gap,.277,s,1)
                    hook(x+s*.17*gap,7.561,.221*gap,.237,s,-1)

    def lower(self,k):
        z=k*3.016
        for x in POSTS:self.column(x,k)
        for y,h,d,r,mat,shell in ((7.793,.314,.266,3.8975,self.red,self.main),
                                 (7.622,.076,.294,3.899,self.edge,self.join),
                                 (7.643,.017,.302,3.891,self.beam,self.join)):
            timber(shell,(-r,y,z),(r,y,z),d,h,mat)
            timber(shell,(k*3.732,y+.011,-3.106),(k*3.732,y+.011,3.106),d*.947,h*.947,mat)
        for a,b in zip(POSTS,POSTS[1:]):
            w=b-a-.232
            self.lattice(.5*(a+b),k,3.024,w,4 if w<2 else 8)
            # Curved aprons at each end, housed in the column behind.
            for x,s in ((a,1),(b,-1)):
                arc=[(.101,6.886),(.158,6.914),(.183,6.921),(.195,6.982),
                     (.244,7.019),(.292,7.066),(.351,7.114),(.449,7.151),
                     (.49,7.19),(.517,7.235),(.405,7.235),(.102,6.981)]
                self.arm.extrude([(x+s*d,y) for d,y in arc],z-.043,z+.043,self.red)

    def clerestory(self,k):
        for side in (False,True):
            d,span,n=(3.129,3.795,9) if side else (1.898,6.256,14)
            def at(v,y):
                return (d*k,y,v) if side else (v,y,d*k)
            for y,h,w,L,mat,sh in ((9.012,.217,.152,.083,self.red,self.main),
                                   (9.106,.059,.196,.126,self.edge,self.join),
                                   (9.741,.143,.188,.108,self.beam,self.main)):
                a=.5*(span+L)
                timber(sh,at(-a,y),at(a,y),w,h,mat)
            self.lattice(0.,k,d,span,n,side,True)
        for x in (-3.129,-1.643,1.643,3.129):
            timber(self.main,(x,8.813,k*1.898),(x,9.948,k*1.898),.154,.158,self.deep)

    def make(self):
        B=self.B
        for k in (-1,1):
            self.lower(k)
            self.clerestory(k)
        B.put(11,self.post,'微收分 · 八柱','s')
        B.put(11,self.base,'石础 · 鼓座','m',.348)
        B.put(11,self.foot,'三道挑圈','f')
        B.put(11,self.main,'阑额与透窗立框','s')
        B.put(11,self.join,'压额与两线收面','m')
        B.put(11,self.block,'栌斗与出跳','m')
        B.put(11,self.arm,'拱臂与曲牙','d')
        B.put(12,self.keys,'楣下透花 · 四八四','m')
        B.put(12,self.screen,'重檐透窗 · 十四与九','m')
        camera(B.cols[7],'穿堂 · 望檐',(.63,6.36,.094),(-1.114,7.978,-2.11),53)

"""Build one editable short crossing. Run from Blender with -- new.blend east|west.

To export an existing master, use tools/studio/export.py; do not rebuild it.
"""
import json
import math
from pathlib import Path
import random
import sys
import bpy
from mathutils import Matrix

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from stonework import (Shell, startup, group, empty, camera, sunlight, save,
                       destination, instance, projected, finish, patina, patina_group)
from short_arch import EAST, WEST, TOPS
from stations import CHECKS
from masonry import divisions, intrados, voussoir, spandrel, face_rows, dress


class Crossing:
    def __init__(self, B):
        self.B = B
        self.rng = random.Random(4217 if B == EAST else 6329)
        self.scene = startup('曲院 · '+('东短拱' if B == EAST else '西后拱'),
                             B.world(0,0,0), B.vector)
        root = self.scene.collection
        self.ring = group(root, '01 · 券脸 / 拱腹 / 砌体', 4)
        self.step = group(root, '02 · 石阶 / 坡脚 / 桥心', 4)
        self.rail = group(root, '03 · 望柱 / 透孔栏板 / 顺水石', 3)
        self.walk = group(root, '04 · 平桥 / 支承 / 牵石', 4)
        self.wear = group(root, '05 · 咬合 / 收口 / 蚀痕', 7)
        self.proxy = group(root, '06 · 碰撞 / 遮雨 · 辅助', 1)
        self.proxy.hide_render = True
        self.proxy.hide_viewport = True
        self.rig = group(root, '07 · 复拍站点 / 斜射诊断', 5)
        self.keys = {}
        self.rough = finish('旧青石 · 立面','9a968a')
        self.worn = finish('青灰石 · 扶手','82847b',.66)
        self.foot = finish('青灰石 · 栏底','71756a')
        self.top = finish('清水磨 · 披水','96968c',.49)
        self.cut = finish('内膛 · 槽底','717364')
        self.joint = finish('座浆 · 阴缝','625e53')
        self.black = finish('积渍 · 底衬','635f54')
        self.wedge = finish('券脸 · 石楔','a7a596',.74,4,59)
        self.belly = finish('拱腹 · 湿石','8e928b',.7,4,60)
        self.return_stone = finish('券石 · 回口','91948c')
        self.moss = finish('入水 · 青苔','6d715d',.77,15,241)
        self.crown = finish('踏面 · 脚步','a09e91',.66,4,64+B.out)
        self.pale = finish('踏步立面 · 细錾','96978d')
        self.scar = finish('钝角 · 缺口','756c60')
        self.scene['bridge'] = B.key
        self.scene['route'] = 'lotusFront / lotusRear → LotusBridge.inl'
        self.scene['rise_m'] = (B.crest-B.level)/B.rises
        self.scene['r_m'] = B.r
        self.scene['export'] = 'bridges/'+B.key+'-{s,m,d,f}; edited source; terrain, water and sky belong to GL'
        self.scene['evidence'] = 'See REFERENCES.md and survey.csv. Rear railing and stone layout are estimates.'
        self.scene['weather'] = 'static geometry; runtime wetness, snow + water caustics. No visitor or portal tags.'

    def put(self, shell, col, label, layer, *args, **kwargs):
        return shell.make(col, label, self.B.key+'-'+layer if layer else None, *args, **kwargs)

    def vault(self):
        B, rng = self.B, self.rng
        wall, barrel, ring = Shell(), Shell(), Shell()
        spandrel(B,wall,self.joint)
        self.put(wall,self.ring,'拱心 · 伏券背衬','s')
        cuts = divisions()
        # A staggered joint interrupts the long, formerly continuous dark stripes.
        for j,(a,b) in enumerate(cuts):
            st = [-B.side+.013, -.49 if j%2 else -.219, .31 if j%2 else .571, B.side-.013]
            for lo,hi in zip(st, st[1:]):
                intrados(barrel,B.spring,B.r,B.side,a,b,lo,hi,self.belly,self.black,
                         rng.uniform(.88,1.065),gap=.0037)
        self.put(barrel,self.ring,'拱腹 · 三道错缝桶拱','s')
        for sign in (-1,1):
            face = '东' if sign<0 else '西'
            ring, cheek = Shell(), Shell()
            dings=[]
            for j,(a,b) in enumerate(cuts):
                key = j==len(cuts)//2
                zback = sign*(B.side-.042)
                relief = .091 if key else rng.uniform(.071,.078)
                profile = voussoir(ring,B.spring,B.r,.157 if key else rng.uniform(.147,.154),
                           a,b,zback,relief,self.wedge,self.return_stone,
                           1.09 if key else rng.uniform(.86,1.04),
                           bevel=rng.uniform(.0051,.0081),gap=rng.uniform(.004,.0075))
                # Specific broken arrises on the springers and two settled shoulders.
                # UVs remain attached to the original clean face in the key stack.
                w = {4:(1,.007),8:(6,.009),12:(3,.004),15:(2,.012),19:(5,.004),24:(1,.009)}
                i = j if sign < 0 else len(cuts)-1-j
                if i in w:
                    k,drag = w[i]
                    normal = (a+b)/2
                    amount = .72*drag if k < 4 else -.51*drag
                    dings.append((profile[k],(amount*math.sin(normal),amount*math.cos(normal),-sign*drag)))
            obj = self.put(ring,self.ring,face+'券 · 楔石与键石','m')
            dress(obj,dings)
            face_rows(B,cheek,rng,sign,self.rough,self.moss)
            self.put(cheek,self.ring,face+'肩 · 退台灰缝','m')
        # Buttresses return from the visible face below both level landings.
        for sx in (-1,1):
            back, nose = Shell(), Shell()
            for j,(y0,y1) in enumerate(zip((-.353,-.009,.232,.493,.756),(-.016,.225,.486,.749,.882))):
                dz = B.side - (.055 if j%2 else .033)
                seam = (-.35,.21,-.12,.17,.33)[j]
                for i,(lo,hi) in enumerate(((-dz,seam-.003),(seam+.003,dz))):
                    back.block(sx*(B.foot-.086),sx*(B.foot+.116+rng.uniform(-.006,.005)),
                               y0,y1,lo,hi,self.moss if j==0 else self.rough,rng.uniform(.81,.98))
            self.put(back,self.ring,'拱脚 · 转角抱石','d',.006,1)
            for k in (-1,1):
                nose.shaft(sx*(B.foot-.146),k*(B.side-.118),
                           [(-.327,.481,.382),(.046,.461,.36),(.14,.411,.321),
                            (.146,.406,.319),(.162,.362,.282)],
                           self.moss,.876,corner=.035)
            self.put(nose,self.ring,'水痕 · 护脚头石','m',.004,1)

    def pavement(self):
        B, rng = self.B, self.rng
        tread = B.run/B.rises
        rise = (B.crest-B.level)/B.rises
        side = B.width-.105
        profile = Shell()
        detail = Shell()
        wear = []
        # Measured from the near side of each tread. These small repairs,
        # not the span or stair layout, are local art direction.
        chips = {(-1,1):(-.319,.044,.007), (-1,3):(.715,.065,.009),
                 (-1,4):(-.806,.047,.012), (-1,5):(.219,.046,.007),
                 (1,2):(.38,.029,.008), (1,3):(-.884,.045,.011),
                 (1,5):(-.456,.072,.009)}
        for sx in (-1,1):
            for j in range(1,B.rises+1):
                # Both ends of an inclined proxy hit each tread centre. At the
                # last station the ramp becomes a flush stone landing.
                a = sx*(B.half+(j-.5)*tread)
                b = sx*min(B.foot, B.half+(j+.5)*tread)
                y = B.crest-j*rise
                l = [(a-sx*.004,y-.213),(b-sx*.003,y-.213),(b-sx*.003,y-.07),
                     (b+sx*.005,y-.057),(b+sx*.010,y-.016),(b-sx*.003,y),
                     (a+sx*.002,y)]
                chip = chips.get((sx,j))
                zz = [-side,-.953,-.562,-.154,.29,.593,.915,side]
                if chip:
                    t,w,amount = chip
                    zz = [z for z in zz if abs(z-t)>w+.011]
                    zz.extend([t-w,t-w*.36,t+w*.169,t+w*.61,t+w])
                    zz.sort()
                tone = rng.uniform(.941,1.03)
                def brushed(p):
                    u = abs(p[2])/side
                    dry = math.exp(-((p[2]-.041*sx)/.472)**2)
                    return tone*(.846+.20*(1-u)+.057*dry+.034*math.sin(p[2]*10.+j))
                rows = profile.loft([[(x,h,z) for x,h in l] for z in zz],
                      [self.black,self.foot,self.cut,self.pale,self.top,self.crown,self.pale],brushed)
                for z,row in zip(zz,rows):
                    worn = .0039 * math.exp(-((z-.026*j)/.561)**2)
                    scar = amount*max(0,1.-abs(t-z)/w) if chip else 0.
                    wear += [(row[4],(-sx*(worn+scar*.662),-.93*scar,0.)),
                             (row[5],(-sx*(worn+scar),-worn-scar*.72,0.)),
                             (row[6],(0.,-.57*worn,0.))]
                # A cut line behind the softened step nose. The tread itself
                # holds an uninterrupted snow UV across all six courses.
                if j != B.rises:
                    for z0,z1 in [(-side+.023,-.36),(-.351,.247),(.252,side-.024)]:
                        p = b+sx*.008
                        detail.extrude([(p-sx*.004,y-.047),(p+sx*.002,y-.045),
                                        (p+sx*.004,y-.038),(p-sx*.002,y-.036)],
                                       z0,z1,self.cut,rng.uniform(.92,1.035))
        a = B.half+.5*tread
        span = [(-a,-.28),(-.28,.267),(.267,a)]
        for u,v in span:
            x0, x1, y = u+.0025,v-.0025,B.crest
            profile.extrude([(x0,y-.236),(x1,y-.236),(x1,y-.015),
                             (x1-.012,y),(x0+.012,y),(x0,y-.014)],
                            -side,side,[self.black,self.pale,self.top,self.crown,self.top,self.pale],
                            rng.uniform(.927,1.042))
        treads=self.put(profile,self.step,'六级双坡 · 石阶与拱顶三板','s')
        dress(treads,wear)
        self.put(detail,self.wear,'踏步唇 · 分段錾线','f')
        # Return the deck to both sides of the vault under the handrail.
        core = Shell()
        for sx in (-1,1):
            x = sx*B.foot
            core.block(x-sx*.21, x+sx*.142, B.level-.256, B.level-.185, -B.side,B.side,self.black)
        self.put(core,self.step,'坡脚 · 过梁','m')

    def curb(self,x0,x1,side,col):
        B = self.B
        gap = math.copysign(.0023, x1-x0)
        x0, x1 = x0+gap, x1-gap
        z, y0, y1 = side*B.width, B.floor(x0), B.floor(x1)
        sk = Shell()
        sec = [(-.098,-.167),(.098,-.167),(.112,-.157),(.112,.062),
               (.101,.073),(-.102,.073),(-.112,.061),(-.112,-.157)]
        sk.course(x0,x1,y0,y1,z,sec,[self.black,self.cut,self.foot,self.top,
                                     self.rough,self.top,self.foot,self.cut],self.rng.uniform(.928,1.045))
        self.put(sk,col,'缘石 · 退口','s')
        lip = Shell()
        lip.course(x0,x1,y0,y1,z,[(-.116,-.188),(.116,-.188),(.127,-.179),(.127,-.159),
                   (.106,-.146),(-.106,-.146),(-.126,-.159),(-.126,-.179)],
                   [self.black,self.cut,self.foot,self.rough,self.foot,self.rough,self.foot,self.cut])
        self.put(lip,col,'缘石 · 反坡滴水','m')
        if abs(x1-x0)>1.25:
            line=Shell()
            for k in (-1.,1.):
                line.course(x0+.003*(x1-x0),x1-.003*(x1-x0),y0+.003*(y1-y0),
                            y1-.003*(y1-y0),z+k*.112,
                            [(-.002,.025),(.002,.025),(.002,.035),(-.002,.035)],
                            self.cut,.97)
            self.put(line,self.wear,'缘石 · 阴刻细线','f')

    def post(self,x,side,top,wide=True):
        B = self.B
        y = B.floor(x)
        depth = .193 if wide else .167
        z = side*B.width
        key = ('post',round(top-y,4),wide)
        if key in self.keys:
            px,pz,objects = self.keys[key]
            for ob in objects:
                instance(ob,self.rail,ob.name.split('.')[0],(x-px,0,z-pz))
            return
        objs = []
        post = Shell()
        post.block(x-.018,x+.018,y-.162,y+.044,z-.096,z+.096,self.black)
        post.shaft(x,z,[(y+.029,depth,depth),(top-.057,depth-.003,depth-.002),
                    (top-.031,depth+.011,depth+.011),(top-.018,depth+.011,depth+.011),
                    (top,depth-.025,depth-.025)],self.worn,
                   lambda p:.91+.13*(p[1]-y)/(top-y),corner=.012)
        objs.append(self.put(post,self.rail,'望柱 · 四角折肩','s'))
        toe = Shell()
        toe.shaft(x,z,[(y+.072, depth+.029,depth+.029),(y+.132, depth+.029,depth+.029),
                  (y+.154,depth-.001,depth-.001)],self.foot,corner=.012)
        objs.append(self.put(toe,self.rail,'望柱 · 矮柱座','m',.0028,1))
        lip = Shell()
        lip.shaft(x,z,[(top-.066,depth-.003,depth-.003),(top-.058,depth+.002,depth+.002),
                      (top-.049,depth+.003,depth+.003)],self.cut,.87,corner=.011)
        objs.append(self.put(lip,self.rail,'望柱 · 细箍','d'))
        self.keys[key] = (x,z,objs)

    def pierced(self,x0,x1,side,t0,t1,style):
        B = self.B
        z = side*B.width
        # The outside and the long low opening both follow the landings.
        # Eight corners leave short, unequal shoulders at the jambs.
        body, coping, foot, shoulder = Shell(),Shell(),Shell(),Shell()
        d=abs(x1-x0)
        y0,y1 = B.floor(x0),B.floor(x1)
        if style=='crest':
            a,b,c = TOPS[side]
            t0,t1 = y0+a,y1+a
            sill=(c,c)
            clear=(b,b)
        elif style=='slope':
            sill=(.127,.141)
            clear=(.218,.259)
        else:
            sill=(.113,.112)
            clear=(.274,.271)
        def pos(s,h,across=0.):
            u=s/d
            return x0+(x1-x0)*u, y0+(y1-y0)*u+h, z+across
        low,high=.093,d-.093
        out=[(low+.011,.079),(high-.014,.079),(high,.092),
             (high,t1-y1-.071),(high-.017,t1-y1-.055),
             (low+.023,t0-y0-.055),(low,t0-y0-.076),(low,.090)]
        w0,w1=low+.069,high-.068
        window=[(w0+.032,sill[0]),(w1-.038,sill[1]),(w1,sill[1]+.019),
                (w1,clear[1]-.021),(w1-.034,clear[1]),
                (w0+.035,clear[0]),(w0,clear[0]-.018),(w0,sill[0]+.022)]
        # Use slightly different cuts on the inner face, leaving a projecting
        # drip just above the true opening on the outside.
        front,back=[],[]
        for k,loops in ((side,front),(-side,back)):
            for ring in (out,window):
                loops.append(body.line([pos(s,h,k*.068) for s,h in ring],self.rng.uniform(.935,1.014)))
        body.stitch(*front,self.worn)
        body.stitch(*back,self.worn)
        body.stitch(front[0],back[0],self.worn)
        body.stitch(front[1],back[1],self.cut)
        self.put(body,self.rail,'透孔 · '+{'crest':'顶板','slope':'斜栏','landing':'平栏'}[style],
                 's',.0044,1)
        q0,q1 = pos(low-.003,0.),pos(high+.003,0.)
        lo,hi=q0[0],q1[0]
        coping.course(lo,hi,q0[1]+t0-y0,q1[1]+t1-y1,z,
                    [(-.071,-.061),(-.084,-.047),(-.084,-.022),(-.077,-.011),
                     (-.015,0.),(.014,0.),(.077,-.011),(.084,-.022),(.084,-.047),(.071,-.061)],
                    self.top,self.rng.uniform(.938,1.02))
        self.put(coping,self.rail,'披水 · 双坡压顶','s',.0025,1)
        foot.course(lo,hi,q0[1],q1[1],z,
                    [(-.093,.071),(-.093,.084),(-.077,.102),(.077,.102),(.093,.084),(.093,.071)],
                    self.foot)
        self.put(foot,self.rail,'栏底 · 承托线脚','m',.002,1)
        if style=='slope':
            # Small centre tongue leaves the two narrower slots visible in 1575.
            x,y,_=pos(d*.505,0.)
            shoulder.shaft(x,z,[(y+.094,.117,.104),(y+.162,.073,.127),(y+.268,.079,.118)],
                           self.foot,.928,corner=.005)
            self.put(shoulder,self.rail,'坡栏 · 中撑','s',.0021,1)
        drip = Shell()
        for k in (-1.,1.):
            drip.course(lo,hi,q0[1]+clear[0],q1[1]+clear[1],z+k*.069,
                        [(-.003,.008),(.003,.008),(.005,.019),(.002,.024),(-.004,.024)],
                        self.cut)
        self.put(drip,self.wear,'栏板 · 退水唇','d')

    def low_rail(self,x0,x1,side,y0,y1,label,depth=.144,height=.137):
        z = self.B.width*side
        half = depth/2
        # Half-tenons sit inside, rather than sharing an end cap with the
        # adjacent rail. This keeps hard edges and shadows stable under zoom.
        t=.069/abs(x1-x0)
        u=t*(x1-x0)
        x0,x1=x0+u,x1-u
        y0,y1=y0+t*(y1-y0),y1-t*(y1-y0)
        sl = Shell()
        sec = [(-half+.009,-height),(half-.009,-height),(half,-height+.009),
               (half,-.019),(half-.013,-.006),(0.,0.),(-half+.013,-.006),
               (-half,-.019),(-half,-height+.009)]
        sl.course(x0,x1,y0,y1,z,sec,
                  [self.cut,self.foot,self.worn,self.worn,self.top,self.top,
                   self.worn,self.worn,self.foot],self.rng.uniform(.919,1.043))
        self.put(sl,self.rail,label,'s')
        shadow = Shell()
        shadow.course(x0,x1,y0,y1,z,[(-half-.002,-height+.018),(half+.002,-height+.018),
                      (half+.004,-height+.029),(-half-.004,-height+.029)],self.cut)
        self.put(shadow,self.wear,'平栏 · 细边','d')

    def crest_insert(self):
        # Snapshot the B1 piece for editing/inspection only. It is exported from
        # the B1 master into the bridge in C++, never exported a second time.
        ref = group(self.rail,'参考 · 首件由 LotusCrest.blend 单独导出',6)
        path = HERE.parent/'panel'/'LotusCrest.blend'
        names = []
        with bpy.data.libraries.load(str(path),link=False) as (src,dest):
            dest.objects = src.objects
        for ob in dest.objects:
            if ob.get('wl_asset')!='panel/lotus-crest':
                bpy.data.objects.remove(ob,do_unlink=True)
                continue
            names.append(ob.name)
            ob['wl_reference'] = ob['wl_asset']
            del ob['wl_asset']
            ob.location += projected((0,self.B.crest,-self.B.width))
            ob.hide_select = True
            ref.objects.link(ob)
        assert len(names)>0

    def parapet(self):
        B = self.B
        for side in (-1,1):
            self.curb(-B.half,B.half,side,self.rail)
            if B == EAST and side == -1:
                self.crest_insert()
            elif B == EAST:
                self.pierced(-B.half,B.half,side,0,0,'crest')
            else:
                self.low_rail(-B.half,B.half,side,B.cap-.042,B.cap-.042,'西后拱 · 平顶扶手',.145,.151)
            for sign in (-1,1):
                a,b=sign*B.half,sign*B.foot
                self.post(a,side,B.cap)
                self.post(b,side,1.769)
                self.curb(a,b,side,self.rail)
                if B==EAST:
                    self.pierced(a,b,side,B.crest+TOPS[side][0],1.692,'slope')
                else:
                    # 1558 shows a low open rail on the rear bridge. The shape
                    # of the crest is less certain than the measured sightline.
                    self.low_rail(a,b,side,B.cap-.042,1.698,'西后拱 · 斜扶手',.148,.159)
                    self.low_rail(a,b,side,B.crest+.192,B.level+.194,'西后拱 · 低枋',.151,.123)
                    centre=(a+b)*.5
                    self.post(centre,side,(B.cap+1.737)/2,False)

    def supports(self,x):
        B = self.B
        level, span = B.level, B.width-.123
        key='support'
        if key in self.keys:
            ref, parts=self.keys[key]
            for o in parts:
                instance(o,self.walk,o.name.split('.')[0],(x-ref,0,0))
            return
        leg, footing, rebate, collar = Shell(),Shell(),Shell(),Shell()
        for side in (-1,1):
            z=side*span
            leg.shaft(x,z,[(-.461,.268,.318),(.676,.245,.29),(.719,.282,.332)],
                      self.rough,lambda p:max(.53,min(.84,.512+p[1]*.682)),corner=.014)
            # The dark saturation line moves over the stepped foot with
            # water reflections; it is never painted into the lake surface.
            footing.shaft(x,z,[(-.361,.326,.366),(.113,.316,.357),(.189,.287,.327),
                          (.208,.269,.307)],self.moss,.95,corner=.024)
            collar.shaft(x,z,[(.607,.264,.308),(.651,.304,.366),(.69,.313,.375)],
                         self.cut,.934,corner=.027)
            rebate.shaft(x,z,[(.213,.272,.319),(.226,.273,.319),(.232,.261,.309)],
                         self.black,.901,corner=.019)
        # Cross beam has real chamfered ends instead of a floating square line.
        w=B.out-.034
        outline = [(-w+.063,.665),(-w,.719),(-w,.821),(-w+.026,.839),
                   (w-.026,.839),(w,.821),(w,.719),(w-.063,.665)]
        leg.loft([[(u,h,z) for z,h in outline] for u in (x-.176,x+.176)],
                 self.foot,.941)
        objs = [self.put(leg,self.walk,'平桥 · 桩与横枕','s'),
                self.put(footing,self.walk,'平桥 · 入水桩脚','m'),
                self.put(collar,self.walk,'桩颈 · 收分','d',.0042,1),
                self.put(rebate,self.wear,'桩脚 · 蚀线','f')]
        self.keys[key]=(x,objs)

    def approach(self):
        B = self.B
        y = B.level
        for sign in (-1,1):
            stations = B.stations(sign)
            start, end = stations[0], stations[-1]
            total = abs(end-start)
            count = round(total/.834)
            side = B.width-.103
            floor,joist = Shell(),Shell()
            # Dark fitted bedding separates adjacent step slabs and closes
            # narrow joints under the unobstructed walking surface.
            floor.block(start,end,y-.242,y-.11,-B.out,B.out,self.foot,.915)
            for j in range(count):
                a = start+(end-start)*j/count+sign*.0026
                b = start+(end-start)*(j+1)/count-sign*.0026
                # One bonded paving stone with a softened transverse edge.
                prof=[(a,y-.132),(b,y-.132),(b,y-.009),(b-sign*.009,y),
                      (a+sign*.008,y),(a,y-.008)]
                floor.extrude(prof,-side,side,
                              [self.foot,self.cut,self.pale,self.crown,self.pale,self.cut],
                              self.rng.uniform(.927,1.029))
            self.put(floor,self.walk,'平桥 · 石面拼板','s')
            for side in (-1,1):
                z=side*(B.width-.179)
                joist.course(start,end,y,y,z,
                             [(-.089,-.313),(.089,-.313),(.107,-.292),(.107,-.234),
                              (-.107,-.234),(-.107,-.292)],self.foot,.837)
            self.put(joist,self.walk,'平桥 · 纵枕','m')
            for j,(a,b) in enumerate(zip(stations,stations[1:]),1):
                last=j==len(stations)-1
                for side in (-1,1):
                    self.post(b,side,1.741,last)
                    self.curb(a,b,side,self.walk)
                    if j==1 and B==EAST:
                        self.pierced(a,b,side,1.692,1.672,'landing')
                    else:
                        self.low_rail(a,b,side,1.673 if j>1 else 1.691,
                                      1.673,'平桥 · 架空扶手',depth=.156,height=.145)
                if j%2 or last:
                    self.supports(b)

    def controls(self):
        B = self.B
        origin = empty(self.rig,'局部原点 · 湖面',size=.52)
        origin['axis_xz'] = B.vector
        origin['runtime_xyz_m'] = B.world(0,0,0)
        control = Shell()
        wall = Shell()
        spans = [(-B.north,-B.foot),(-B.foot,-B.half),(-B.half,B.half),
                 (B.half,B.foot),(B.foot,B.south)]
        for a,b in spans:
            y0,y1 = B.floor(a),B.floor(b)
            control.course(a,b,y0,y1,0,[(-B.out,-.012),(B.out,-.012),(B.out,0),(-B.out,0)],self.pale)
            for sign in (-1,1):
                wall.course(a,b,y0,y1,sign*B.width,[(-.086,0.),(.086,0.),(.086,.63),(-.086,.63)],
                            self.cut)
        self.put(control,self.proxy,'步面 · 每段踏步中点','')
        self.put(wall,self.proxy,'护栏 · 直径 172 mm','')
        roof=Shell()
        for j in range(87):
            a = math.pi*(j/87-.5)
            b = math.pi*((j+1)/87-.5)
            h = B.spring+.5*B.r*(math.cos(a)+math.cos(b))
            roof.block(B.r*math.sin(a),B.r*math.sin(b),h,h+.014,-B.side,B.side,self.rough)
        for a,b in ((-B.north,-B.foot),(B.foot,B.south)):
            roof.block(a,b,B.level-.242,B.level-.226,-B.out,B.out,self.rough)
        self.put(roof,self.proxy,'遮雨 · 桥底净高','')

    def cameras(self):
        B = self.B
        s = self.scene
        # Convert the complete row-major camera transforms once into the
        # bridge's own local frame. Do not convert the lens or refit the eye.
        x,z=B.origin
        a,b=B.vector
        view = Matrix(((a,-b,0,-a*x-b*z),
                       (b, a,0,-b*x+a*z),
                       (0, 0,1,0),(0,0,0,1)))
        specs=json.loads((HERE.parent/'survey'/'cameras.json').read_text())['views']
        for label in (('K1A1575','K1A1566','K1A1558','T02') if B==EAST else ('K1A1558',)):
            l=specs[label]
            data=bpy.data.cameras.new(label)
            data.sensor_fit='HORIZONTAL'
            data.sensor_width=36.
            data.lens=l['lens_mm']
            data.clip_start=l['clip_start_m']
            data.clip_end=l['clip_end_m']
            obj=bpy.data.objects.new(label,data)
            self.rig.objects.link(obj)
            obj.matrix_world=view@Matrix(l['matrix_world'])
            obj['image_px']=(l['width'],l['height'])
            obj['slate']=l['original']
            obj['width_px'],obj['height_px']=l['width'],l['height']
        for name,span,eye,aim,vfov in CHECKS:
            if span!=B:
                continue
            obj=camera(self.rig,name,eye,aim,vfov)
            if name in ('from-pond','rear'):
                s.camera=obj
        sunlight(self.rig,B.local(x-.19935*10,.58967*10,z+.78265*10))

    def build(self, dst):
        self.vault()
        self.pavement()
        self.parapet()
        self.approach()
        # A live field over the individual blocks breaks long, mechanically
        # even joints. The small independent B1 insert keeps its own finish.
        weather = patina_group()
        for obj in list(self.scene.objects):
            if 'wl_asset' not in obj:
                continue
            strength = 0.
            if any(s in obj.name for s in ('拱腹','券 · 楔石','肩 · 退台','拱脚')):
                strength = .735
            if any(s in obj.name for s in ('缘石 · 退口','透孔 · ','望柱 · 四面','桩与横枕')):
                strength = .533
            if strength:
                patina(obj,weather,strength)
        self.controls()
        self.cameras()
        bpy.context.view_layer.update()
        save(dst, (0,1.17,0),8.1,eye=(2.12,1.81,-6.8))


if __name__=='__main__':
    which=sys.argv[sys.argv.index('--')+2]
    Crossing({'east':EAST,'west':WEST}[which]).build(destination())

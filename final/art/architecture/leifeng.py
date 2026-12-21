"""Leifeng, per-floor 45 degree fields. Real assembly uses eight local frames.

The editable south field owns its positive-X corner. Seven linked duplicates
in collection 70 are for checking work in the round. Export only one field.
"""
from __future__ import annotations
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

from math import tan,cos,sin,pi
from random import Random
from atelier import *
from tiling import span

APOTHEM=tan(pi/8)
CENTER=(1.417,1231.969)
LEVELS=(49.85,61.49,68.933,76.041,82.88,95.55)
EAVES=(55.24,65.523,72.86,79.88,86.874)
ROOFS=(17.645,14.034,13.475,12.694,12.159)
GALLERIES=(15.371,12.031,11.633,11.053,10.582)
WALLS=(12.011,9.404,8.963,8.572,7.905)
SOUTH=Bay(V(),X)
IN=-Y
BODY=Finish('Copper | 铜构底色',0x984938,LACQUER,.57)
VARNISH=Finish('Vermilion | 朱红仿木',0x9D5038,LACQUER,.48)
DUSK=Finish('Burnt umber | 枘头暗漆',0x65382A,LACQUER,.53)
RUSSET=Finish('Eaves | 铜飞椽',0xA55543,LACQUER,.5)
OCHRE=Finish('End | 橙红端漆',0xB05D41,LACQUER,.51)
RUB=Finish('Copper lip | 橇边',0xB77F5A,BRONZE,.52)
PATINA=Finish('Patina | 铜绿',0x5C6558,BRONZE,.59)
DARK=Finish('Tarnish | 铜檩',0x4C524D,BRONZE,.59)
DRUM=Finish('Tarnish edge | 饰瓦当',0x787E78,BRONZE,.61)
GLINT=Finish('Bell | 铜铃与金箍',0xCEA65B,GILT,.36)
ELECTRUM=Finish('Fire gilt | 鎏金边',0xC6944B,GILT,.47)
METAL=tuple(Finish(f'Pan {i} | 青灰铜瓦',v,BRONZE,.62) for i,v in enumerate(
    (0x394749,0x404B4F,0x475151,0x444C50,0x404B4C)))
BONE=Finish('Plinth | 粉白压边',0xDBD9C9,STONE,.72)
BOARD=Finish('Panel | 乳白矮栏',0xC7C5B6,STONE,.77)
TRIM=Finish('Band | 浅灰石栏',0x93978C,STONE,.7)
HARDWOOD=Finish('Veneer | 内层木面',0x744635,WOOD,.59)
PANE=Finish('Tint | 玻璃压边',0x456367,BRONZE,.27)
BRONZE_GRID=Finish('Bronze rail | 扶栏',0x3D565A,BRONZE,.57)
LIGHT=Finish('Downlight | 檐灯',0xFCD589,LANTERN,.51)
HIDDEN=Finish('Concealed lamp | 檐后散光',0xEDC47C,LANTERN,.61,218)
GLASS=tuple(Finish(f'Glazing {i+1} | 内退灯窗',v,WINDOW,.43,s) for i,(v,s) in enumerate(
    ((0x91765B,.11),(0xAC936B,.62),(0x806048,.18),(0xAC8A62,.33))))
FLOOR=tuple(Finish(f'Sill {i} | 栏下踏面',v,PAVING,.73) for i,v in enumerate((0x9F978A,0x9B968C,0x8D897F)))


class Field(Building):
    def __init__(self,key,label,level,stations):
        super().__init__(key,label,Datum(CENTER,(1.,0.),level),'a',shots=stations)
        self.pivot['field_degrees']=45.
        self.pivot['assembly_count']=8
        self.pivot['positive_corner_owner']=True
        self.pivot['assembly']='南向第一扇区导出 1 次。70 内的七组关联副本用于母版复核。'

    def finish(self):
        super().finish()
        preview=group('70 · 整层校核 | Linked sectors')
        for key,c in self.layers.items():
            for obj in c.objects:
                for i in range(1,8):
                    replica=obj.copy()
                    del replica['wl_asset']
                    replica['sector']=i
                    replica.name='扇区 '+str(i+1)+' · '+obj.name
                    preview.objects.link(replica)
                    replica.matrix_local=Matrix.Rotation(-i*pi/4,4,'Z') @ obj.matrix_local
        bpy.context.view_layer.update()


class Level(Field):
    def __init__(self,i):
        origin=LEVELS[i]
        super().__init__('lf'+str(i+1),f'雷峰塔 · 明层 {i+1}',origin,
                         ('leifeng-roof','leifeng-gallery','leifeng-overview','leifeng-balcony','O07'))
        self.i=i
        self.first,self.last=i==0,i==4
        self.height=LEVELS[i+1]-origin
        self.eave=EAVES[i]-origin
        self.g=GALLERIES[i]
        self.r=WALLS[i]
        self.roof=ROOFS[i]
        self.apex=1.927 if self.last else self.r-.023
        self.rise=self.height-self.eave if self.last else 4.157 if self.first else 1.568
        self.run=self.roof-self.apex
        self.curl=(.926,.719,.705,.69,.706)[i]
        self.throat=(.464,.488,.492,.501,.418)[i]
        self.gallery=self.g-.439
        self.pivot['apothem_m']=[self.r,self.g,self.roof,self.apex]
        self.pivot['deck_eave_next_m']=[origin,EAVES[i],LEVELS[i+1]]
        self.pivot['slope_coefficients']=[self.throat,self.curl,self.rise]

    def at(self,u,t):
        """Ruled copper courses on a curved roof, closed exactly at +/-1."""
        r=self.roof-self.run*t
        corner=max(0.,(abs(u)-.43)/.57)
        h=self.eave+self.rise*t*(self.throat+(1.-self.throat)*t)
        h+=self.curl*corner**2*(.4+.6*corner)*(1-t)**2
        return V((u*APOTHEM*r,-r,h))

    def epilogue(self):
        self.cover.roof(V(),2*self.roof,2*self.roof,self.eave+.38*self.rise)
        # Wireframe of the public, eight-sided gallery and its controlled
        # boundary. The floor surfaces remain native octFloor()/platform().
        for j in range(8):
            side=SOUTH.angle(j*pi/4)
            self.cover.wall(side(-self.r*APOTHEM,self.r),side(self.r*APOTHEM,self.r),.123,0.,self.height)
            if not self.first:
                self.cover.wall(side(-self.g*APOTHEM,self.g),side(self.g*APOTHEM,self.g),.073,0.,1.069)
            for t in (-1.,-1./3,1./3):
                point=side(t*APOTHEM*self.gallery,self.gallery)
                self.cover.wall(point,point,.244 if self.first else .201,0.,self.eave-.243)
        self.save('Leifeng'+str(self.i+1)+'.blend',(self.roof*.72,-self.roof*1.46,self.eave-.87),
                  (self.roof*.252,-self.roof*.77,self.eave-.11),41.)


def mould(p,face,width,y,z,w,h,colour=BODY):
    """Mortised bracket with a bevelled centre, rebated underside and turned-up ends."""
    line=[(0,-.5),(.23,-.5),(.33,-.313),(.366,-.119),(.47,-.11),(.5,.177),(.5,.5)]
    coords=[face(a*width,y,z+b*h) for a,b in line]
    coords.extend(face(-a*width,y,z+b*h) for a,b in reversed(line[1:]))
    p.carved(coords,face.n,w,colour)


def cluster(p,face,z,s,*,second=False,corner=False,bright=True):
    # The transverse block actually carries the projecting arm and paired
    # outer corbels. Across and along the diagonal both end in a saddle.
    t=face.move(0,0,z)
    t.bar(p.m,0,0,-.51*s,.417*s,.426*s,.192*s,DUSK,edge=.024*s)
    mould(p.m,t,.949*s,0,-.393*s,.233*s,.209*s,BODY)
    t.bar(p.m,0,.129*s,-.341*s,.193*s,.89*s,.159*s,OCHRE,direction=1)
    tip=t.move(0,.469*s)
    if not second:
        mould(p.d,tip,.839*s,0,-.203*s,.236*s,.238*s,BODY)
        for sign in (-1,1):
            tip.bar(p.d,.31*s*sign,0,-.067*s,.177*s,.292*s,.113*s,DUSK)
            tip.bar(p.f,.31*s*sign,.144*s,-.062*s,.151*s,.019*s,.025*s,RUB)
        t.bar(p.d,0,.618*s,-.137*s,.152*s,.593*s,.154*s,VARNISH,direction=1)
        t.bar(p.d,0,.913*s,-.122*s,.196*s,.1*s,.147*s,BODY,edge=.016*s)
        t.bar(p.f,0,.974*s,-.125*s,.139*s,.023*s,.067*s,RUB)
    for sign in (-1.,1.):
        x=sign*.36*s
        t.bar(p.m,x,.031*s,-.219*s,.174*s,.372*s,.168*s,RUSSET)
        t.bar(p.d,x,.037*s,-.112*s,.143*s,.342*s,.091*s,DUSK)
        t.bar(p.f,x,.213*s,-.215*s,.139*s,.022*s,.044*s,ELECTRUM if bright else RUB)
        if corner:
            side=face.move(0,0,z).angle(sign*pi/8)
            side.bar(p.d,0,.362*s,-.261*s,.159*s,.896*s,.197*s,DUSK,direction=1)
    if bright:
        t.bar(p.d,0,.59*s,-.334*s,.166*s,.034*s,.028*s,ELECTRUM)
        p.f.pipe(t(0,.583*s,-.35*s),t(0,.621*s,-.35*s),.031*s,BRASS,count=8,caps=2)


def bells(p,tip):
    """Three small bronze wind bells on each hip, including the return and clapper."""
    pivot=tip+V((APOTHEM,-1.,0.))*.068-Z*.126
    p.s.pipe(pivot-Z*.642,pivot+.1*Z,.009,BRASS,count=5,caps=0)
    for j in range(3):
        ring=pivot-Z*(.258+j*.216)
        p.s.spindle(ring,[(0,.091),(.032,.079),(.125,.054),(.161,.021)],GLINT,count=8,caps=2)
        p.d.spindle(ring,[(0,.092),(.017,.092),(.024,.086)],GLINT,count=8,caps=0)
        p.f.spindle(ring,[(.041,.078),(.049,.078)],ELECTRUM,count=9,caps=0)
        p.f.spindle(ring,[(-.023,.021),(.004,.028),(.024,.022)],BRASS,count=6)
        p.f.pipe(ring+Z*.017,ring+Z*.064,.013,DARK,count=5,caps=0)


def copperroof(b):
    p=b.part('铜瓦坡面 · 分段弧线与翼角')
    n=8 if b.last else 6
    grid=[[b.at(2*u-1,t) for u in span(16)] for t in span(n)]
    p.s.patch(grid,METAL[0],soft=True)
    # Only the exposed portion carries an underside. The occupied bay
    # is separated from the upper roof volume by a second, lower ceiling.
    # A near-duplicate inner skin on the whole pitch would also fight
    # the outer sheet when framed with a long lens from across the lake.
    shoulder=b.g+.616
    edge_t=(b.roof-shoulder)/b.run
    soffit_steps=[0.,edge_t*.5,edge_t+.013]
    underside=[[b.at(2*u-1,t)-Z*.103 for u in span(16)] for t in soffit_steps]
    p.m.patch(underside,METAL[2],soft=True,flip=True)
    p.s.patch([underside[0],grid[0]],DRUM,soft=True)
    p.m.patch([grid[-1],[q-.132*Z for q in grid[-1]]],DARK,soft=True)
    # Close the outboard web: near the corner a raised rafter otherwise
    # opens a slot behind the carrying beam. Follow the hip on both edges.
    row=[SOUTH(shoulder*APOTHEM*u,shoulder,b.eave-.213) for q in span(16) for u in (2*q-1,)]
    head=[b.at(2*i-1,(b.roof-shoulder)/b.run)-Z*.084 for i in span(16)]
    p.m.patch([row,head],BODY)
    bowed(p.d,[v+.067*Z+.067*IN for v in row],.055,.058,RUB,Y)
    edge=[row[-1] for row in grid]
    u=V((1.,APOTHEM,0.)).normalized()
    tip=V((APOTHEM,-1.,0.)).normalized()
    ridge=[edge[0]+tip*.203+Z*.14,edge[0]+tip*.077+Z*.067]+edge
    bowed(p.s,[v+.094*Z for v in ridge],.199,.204,PATINA,u,.022)
    bowed(p.m,[v+.189*Z for v in ridge],.244,.046,DRUM,u,.009)
    bowed(p.m,[v-.159*Z for v in ridge],.258,.261,BODY,u,.016)
    bowed(p.d,[v+.198*Z for v in ridge],.106,.058,DARK,u,.009)
    for k in (-1.,1.):
        bowed(p.d,[v-.092*Z+u*(k*.129) for v in ridge[1:]],.016,.027,RUB,u)
    p.d.beam(ridge[0]+.111*Z,ridge[0]+.29*Z+tip*.135,.126,.145,DRUM,across=u,edge=.019)
    p.f.spindle(ridge[0]+Z*.111,[(0,.064),(.061,.091),(.123,.043)],DARK,axis=tip,count=9)
    if b.last:
        # Native spire tie reaches the centre of a real forged eye on the
        # high rib. The eye is stitched through its full thickness.
        base=tip*12.991+Z*(88.314-LEVELS[-2])
        p.m.spindle(base,[(-.585,.131),(-.492,.152),(-.433,.137),(-.363,.084),(-.121,.063)],
                    PATINA,count=10,caps=2)
        p.d.spindle(base,[(-.371,.089),(-.332,.089)],BRASS,count=10,caps=0)
        for j in range(12):
            def circle(k):
                a=2*pi*k/12
                return base+.13*(Z*cos(a)+tip*sin(a))
            p.m.pipe(circle(j),circle(j+1),.031,BRASS,count=6,caps=0)
        # A closed clevis hooks round the bronze eye. Its lower end
        # coincides with the native eight-chain endpoint before rotation.
        travel=(Z*1.29-tip*1.164).normalized()
        pad=travel*.113
        for step in range(12):
            def shackle(k):
                a=2*pi*k/12
                return base+pad-.119*travel*cos(a)+.073*u*sin(a)
            p.d.pipe(shackle(step),shackle(step+1),.022,DARK,count=6,caps=0)
        p.d.pipe(base-.139*u-Z*.402,base+.139*u-Z*.402,.035,DRUM,count=8)
        p.d.spindle(base+.181*travel,[(0,.049),(.086,.064),(.122,.056),(.149,.037)],
                    RUB,axis=travel,count=8,caps=2)
    bells(b.part('翼角 · 串铃'),ridge[0])
    fascia=b.part('飞椽 · 排钉与檐口')
    bowed(fascia.m,[q-.093*Z+.014*Y for q in grid[0]],.109,.183,BODY,Y)
    bowed(fascia.d,[q-.062*Z-.037*Y for q in grid[0]],.025,.038,DRUM,Y)
    bowed(fascia.d,[q-.149*Z-.03*Y for q in grid[0]],.031,.023,OCHRE,Y)
    rolls=b.part('铜瓦 · 筒瓦、瓦当与滴水')
    rng=Random(8740+b.i)
    count=(47,39,37,35,33)[b.i]
    pitch=2*b.roof*APOTHEM/count
    radius=pitch*.32
    # The joints are bent into the copper. Stagger adjacent lengths so
    # the reflected stripe runs across a few sheets rather than a whole tier.
    lap=.039/b.run
    for i in range(count):
        a=2*(i+.5)/count-1.
        # Towards the apex the pitch narrows with the apothem.
        # True-bend folds along the fall retain a constant cap height.
        rows=[]
        steps=[(0.,0.)]
        # Match the pan folds even between two raised seams. The upper
        # pitch rises by 8.676 m. A straight roll spanning two folds
        # would stand clear of the curved pan in the middle of a course.
        phase=rng.uniform(-.032,.032)/b.run
        for j in range(1,n):
            t=j/n
            if j%2:
                steps.extend(((t+phase-lap,.002),(t+phase,.017)))
            else:
                steps.append((t,0.))
        steps.append((1.,0.))
        for t,lip in steps:
            cross=[]
            for k in range(5):
                u=a-(.64/count)*cos(pi*k/4)
                h=(.004+lip+radius*.86*sin(pi*k/4))*(1.-(.45 if b.last else .17)*t)
                # Both cheeks run into the sheet. Keep the ridge clear.
                if k in (0,4):
                    h=-.014
                cross.append(b.at(u,t)+Z*h)
            rows.append(cross)
        tint=rng.choice(METAL)
        rolls.d.patch(rows,tint,soft=True)
        q=b.at(a,0)-Y*.083
        rolls.d.spindle(q,[(-.092,radius),(.01,radius*1.04)],DRUM,axis=IN,count=9,caps=2)
        if i%2==0 or b.first:
            rolls.f.spindle(q,[(.009,.858*radius),(.021,.788*radius),(.009,.577*radius)],
                            METAL[3],axis=IN,count=8,caps=0)
        else:
            rolls.f.spindle(q,[(.008,.666*radius),(.016,.423*radius)],METAL[2],axis=IN,count=6,caps=2)
        if i<count-1:
            wing=b.at(a+1./count,0)-Y*.071-Z*.018
            profile=[(-.364,.009),(-.313,-.069),(0,-.118),(.313,-.069),(.364,.009)]
            rolls.f.carved([wing+X*(x*pitch)+Z*z for x,z in profile],IN,.063,tint,caps=2)
        # Split the soffit at the step between the two depths of rafter.
        end=b.at(a,0)-.198*Z-.01*Y
        cut=b.at(a,.82/b.run)-.229*Z
        inside=b.at(a,(b.roof-b.g+.504)/b.run)-.212*Z
        fascia.m.beam(end,cut,.113,.138,RUSSET,across=X,caps=1)
        fascia.d.beam(cut-.033*Z,inside-.077*Z,.122,.171,BODY,across=X,caps=1)
        if i%3==1:
            fascia.f.beam(end-.008*Y,end+.057*Y,.132,.137,OCHRE,across=X,caps=1)
        if i%4==2:
            v=b.at(a,.182/b.run)-Z*.231
            fascia.d.block(v,(.084,.031,.052),HIDDEN)
    if not b.last:
        # White drum and bronze ledge carried above the pitch. The painted
        # drum behind the wall remains at the original world height.
        upper=b.part('平座 · 上层承托与转角')
        row=SOUTH.move(0,b.r+.19)
        half=(b.r+.191)*APOTHEM
        z=b.height-(1.662 if b.first else 1.452)
        for i in range(5):
            at=row.move((i/5-.3)*2*half)
            at.bar(upper.m,0,0,z,.204,.233,1.526,BODY,direction=2)
            at.bar(upper.d,0,.087,z+.041,.268,.344,.231,RUSSET)
            cluster(upper,at,z+.491,.693,second=True,bright=False)


def guard(b):
    p=b.part('平座 · 扶手、矮栏、栏脚')
    width=2*b.g*APOTHEM
    width0=2*(b.g+.19)*APOTHEM
    axis=SOUTH.move(0,b.g)
    axis.bar(p.s,0,.128,-.152,width0,.189,.17,TRIM)
    axis.bar(p.m,0,.13,-.226,width0,.222,.053,BONE,edge=.009)
    axis.bar(p.m,0,.19,-.286,width0,.103,.072,DARK)
    if b.first:return
    axis.bar(p.s,0,0,.279,width,.126,.577,BONE)
    axis.bar(p.m,0,0,.547,width,.167,.096,BONE,edge=.012)
    axis.bar(p.s,0,0,1.018,width,.111,.119,BRONZE_GRID,edge=.024)
    axis.bar(p.d,0,0,.962,width,.089,.028,PATINA)
    step=width/6
    for i in range(6):
        post=axis.move((i-2)*step)
        if i==5:post=post.angle(pi/8)
        post.bar(p.m,0,0,.526,.146,.157,1.061,TRIM,direction=2,edge=.014)
        post.bar(p.d,0,0,.17,.178,.189,.306,BOARD,edge=.013,direction=2)
        post.bar(p.m,0,0,.926,.104,.143,.468,BRONZE_GRID,direction=2,edge=.006)
        post.bar(p.d,0,0,1.146,.144,.175,.076,PATINA,edge=.019)
        p.d.spindle(post(0,0,1.178),[(0,.084),(.039,.082),(.079,.028)],RUB,count=8,caps=2)
        panel=axis.move((i-2.5)*step)
        for d in (-1,1):
            panel.bar(p.d,0,d*.064,.293,step-.247,.034,.292,TRIM,edge=.012)
            panel.bar(p.d,0,d*.079,.292,step-.31,.027,.231,BONE,edge=.01)
            panel.bar(p.f,0,d*.089,.194,step-.337,.017,.02,BOARD)
            for v in (-1,1):
                panel.bar(p.f,(.5*step-.113)*v,d*.081,.659,.126,.044,.055,PATINA,edge=.004)


def gallery(b):
    posts=b.part('回廊 · 铜柱与束腰')
    soffit=b.part('回廊 · 格顶与檐枋')
    joints=b.part('回廊 · 转角铺作与补间')
    width=2*b.gallery*APOTHEM
    line=SOUTH.move(0,b.gallery)
    z=b.eave-.243
    # The floor and the solid below are native octagons. Keep the
    # walking elevation, dress only the traffic surface.
    soil=b.part('回廊 · 细缝石材')
    rng=Random(61941+b.i)
    for j in range(4):
        inner=b.r+j*(b.g-b.r-.111)*.25
        outer=b.r+(j+1)*(b.g-b.r-.111)*.25
        for i in range(10):
            pts=[SOUTH(d*APOTHEM*u,d,.014) for d,u in
                 ((inner+.007,.2*i-.996),(outer-.007,.2*i-.996),(outer-.007,.2*i-.804),(inner+.007,.2*i-.804))]
            soil.d.carved(pts,Z,.022,rng.choice(FLOOR),caps=2)
    for h,d1,d2,finish,target,flip in ((z+.048,b.r-.621,b.g+.52,DUSK,soffit.m,True),
                                              (z+.119,b.r-.621,b.g+.63,DUSK,soffit.s,False)):
        target.patch([[SOUTH(d*APOTHEM*u,d,h) for u in (1.,-1.)] for d in (d1,d2)],finish,flip=flip)
    for y,w,h,d,paint,target in ((-.11,.09,.344,.27,BODY,soffit.s),(.323,-.014,.149,.141,RUSSET,soffit.m),
                                  (.664,.047,.146,.211,DUSK,soffit.m),(.935,.21,.091,.462,BODY,soffit.m),
                                  (.988,.106,.028,.081,ELECTRUM,soffit.d),(-.09,-.399,.062,.089,OCHRE,soffit.d)):
        line.bar(target,0,y,z+w,2*(b.gallery+y)*APOTHEM,d,h,paint)
    for j in range(15):
        t=(j-7)/7.5*APOTHEM
        a,d=b.r,b.gallery+.17
        soffit.d.beam(SOUTH(a*t,a,z+.017),SOUTH(d*t,d,z+.019),.073,.128,RUSSET,caps=0)
        if j%3==1:
            soffit.m.beam(SOUTH(a*t,a,z-.042),SOUTH(d*t,d,z-.053),.117,.172,BODY,caps=0)
            downwash(soffit,line,t*d,-.881,z-.133,.237,.063)
    for t in (-1./3,1./3,1.):
        at=line.move(width*t*.5)
        radius=.244 if b.first else .201
        posts.s.spindle(at(),[(0,radius),(z,radius*.89)],BODY,count=12,caps=0)
        posts.m.spindle(at(),[(0,radius*1.487),(.104,radius*1.496),(.154,radius*1.261),
                             (.182,radius*1.312),(.236,radius*1.247),(.249,radius*1.02)],TRIM,count=12,caps=2)
        posts.d.spindle(at(),[(.243,1.088*radius),(.266,1.119*radius),(.302,1.094*radius)],RUB,count=12,caps=0)
        posts.d.spindle(at(),[(z-.914,radius*.917),(z-.871,radius*.939),(z-.829,radius*.927)],ELECTRUM,count=12,caps=0)
        posts.d.spindle(at(),[(z-.668,radius*.97),(z-.619,radius*1.102),(z-.551,radius*1.181)],DUSK,count=12,caps=2)
        bearing=at.angle(pi/8) if t==1 else at
        cluster(joints,bearing,z-.034,(1.195,.971,.943,.928,.997)[b.i],corner=t==1)
        # The first tier sits above the larger entrance. An additional
        # diagonal tie runs into the wider post. The top tier is smaller
        # but its steeper pitch leaves a deeper bracket reveal.
        if b.first or b.last:
            scale=1.18 if b.first else 1.
            for sign in (-1,1):
                a=bearing(.092*sign,.07,z-.677*scale)
                c=bearing(.707*sign,.072,z-.107*scale)
                joints.d.beam(a,c,.127,.161,VARNISH,edge=.019,across=bearing.n)
                joints.f.beam(a+.061*bearing.n,c+.061*bearing.n,.027,.049,RUB,across=bearing.n)
            seat=bearing.move(0,.057,z-.731*scale)
            seat.bar(joints.m,0,0,.041,.397,.348,.128,RUSSET,edge=.022)
            seat.bar(joints.d,0,.177,.048,.295,.022,.068,GLINT)
            if b.first:
                posts.m.spindle(at(),[(.296,.25),(.452,.268),(.53,.252),(.584,.247)],BODY,count=12,caps=0)
                posts.d.spindle(at(),[(.444,.273),(.471,.273)],ELECTRUM,count=12,caps=0)
    # Between the post heads, the outboard arm is shorter and offset.
    for j in range(3):
        at=line.move((j-1)*width/3)
        cluster(joints,at,z+.127,.874 if b.first else .764,second=False)
        at.bar(joints.m,0,-.069,z-.476,1.551,.19,.262,DUSK)
        at.bar(joints.m,0,.902,z-.221,.402,.145,.057,RUB)
        at.bar(joints.d,0,.891,z-.253,.376,.098,.015,LIGHT)
        for k in (-1,1):
            at.bar(joints.d,k*.556,-.012,z-.463,.267,.168,.126,VARNISH)
            at.bar(joints.f,k*.576,.068,z-.469,.163,.036,.047,RUB)
    if b.first:
        frieze=b.part('首层 · 扁额下波折隔栅')
        for j in range(3):
            clear=width/3-.47
            row=line.move((j-1)*width/3,.013,z-1.111)
            row.bar(frieze.m,0,0,-.019,clear+.095,.185,.171,RUSSET,edge=.007)
            row.bar(frieze.d,0,.102,.04,clear+.076,.089,.043,RUB)
            row.bar(frieze.m,0,-.043,.533,clear+.013,.166,.071,VARNISH)
            count=31
            step=clear/count
            for k in range(count):
                x=(k-15)*step
                path=[row(x+slide,.01,h) for slide,h in ((-.009,.061),(.023,.253),(-.022,.391),(.008,.551))]
                bowed(frieze.d,path,.736*step,.093,OCHRE,row.u)
    if not b.first:
        skirt=b.part('回廊 · 挂落与雨边')
        width=2*b.g*APOTHEM
        for j in range(3):
            x=(j-1)*width/3
            line.bar(skirt.m,x,.469,-.476,width/3-.01,.228,.239,BODY)
            line.bar(skirt.d,x,.578,-.451,width/3-.01,.063,.046,ELECTRUM)
            line.bar(skirt.d,x,.556,-.509,width/3-.01,.067,.051,DUSK)


def windows(b):
    """Inner screening visible through two physically separated planes."""
    p=b.part('回廊 · 压线、透扇和内退灯窗')
    span=b.r*APOTHEM*2
    h=b.eave-.978
    line=SOUTH.move(0,b.r+.113)
    base=.582 if b.first else .454
    for x in (-span/3,0.,span/3):
        row=line.move(x,0)
        w=span/3-.127
        row.bar(p.s,0,0,base*.5,w+.13,.191,base,HARDWOOD)
        row.bar(p.m,0,0,base,w+.129,.236,.096,RUSSET,edge=.009)
        row.bar(p.m,0,0,h,w+.112,.19,.171,OCHRE)
        # The pilaster at the right end is shared, including the corner.
        row.bar(p.s,span/6,0,b.eave*.5,.167,.252,b.eave,DUSK,direction=2)
        row.bar(p.d,span/6,.133,b.eave*.5,.077,.029,b.eave-.372,VARNISH,direction=2)
        for k in range(4):
            frame=row.move((k-1.5)*w/4)
            # Every bay is open between the window and the dark backing
            # drum. Painted screens are confined to the rear shelf.
            depth=(-.622,-.706,-.708,-.689)[k]
            colour=GLASS[(k+b.i+(1 if x>0. else 0))%4]
            frame.bar(p.s,0,depth,(base+h)*.5,w*.25-.064,.076,h-base,colour,direction=2)
            frame.bar(p.m,0,depth-.162,(base+h)*.5,w*.25+.022,.093,h-base+.174,HARDWOOD,direction=2)
            frame.bar(p.m,0,depth+.093,h-.202,w*.25-.019,.176,.08,OAK)
            frame.bar(p.m,.118*w,0,h*.5,.061,.097,h,DUSK,direction=2)
            frame.bar(p.d,0,.029,base*.48,w*.25-.072,.172,base*.592,VARNISH,edge=.008,direction=2)
            frame.bar(p.d,0,.021,h-.172,w*.25-.047,.078,.041,RUB)
            if k%2==0:
                frame.bar(p.d,.067,.024,(base+h)*.5,.032,.063,h-base-.04,PANE,direction=2)
                frame.bar(p.d,-.076,.024,(base+h)*.5,.023,.059,h-base-.04,BRONZE_GRID,direction=2)
        # Visible reveal around a glazed display niche. Shelf, raised plate,
        # slatted front guard and ceiling return all remain actual geometry.
        row.bar(p.m,0,-.397,base+.044,w,.932,.081,BODY)
        row.bar(p.m,0,-.408,h-.015,w,.943,.127,DUSK)
        for z in (base+.304,h-.473):
            row.bar(p.d,0,.046,z,w,.076,.047,RUSSET)
        # Depth layers behind the glass: paired lintels, sloped brass lip,
        # a narrow recessed line concealed above each end display.
        row.bar(p.d,0,-.627,h-.22,w-.177,.142,.086,ELECTRUM)
        row.bar(p.d,0,-.436,base+.141,w-.169,.072,.024,BRASS)
        row.bar(p.d,0,-.442,h-.107,w*.48,.036,.029,HIDDEN)
        for j in range(5):
            xk=w*(j-2)*.181
            row.bar(p.f,xk,-.572,base+.28,.024,.108,.316,DUSK,direction=2)
        for k in (-1,1):
            row.bar(p.m,.46*k*w,-.296,.5*(h+base),.073,.721,h-base,BODY,direction=2)
            row.bar(p.d,.46*k*w,.073,.5*(h+base),.08,.026,h-base,RUB,direction=2)
            row.bar(p.d,.123*k,-.138,base+.129,.062,.229,.092,ELECTRUM)
            row.bar(p.d,.123*k,-.138,h-.112,.051,.183,.139,RUSSET)
        row.bar(p.d,0,-.139,base+.539,.041,.132,.911,BODY,direction=2)
        row.bar(p.d,0,-.128,base+.972,.316,.178,.069,ELECTRUM)
        row.bar(p.d,0,-.128,base+1.253,.233,.164,.512,DUSK)
        row.bar(p.d,0,-.141,base+1.263,.145,.217,.412,RUSSET,direction=2,edge=.016)
        for z in (base+1.069,base+1.467):
            row.bar(p.f,0,-.033,z,.181,.042,.027,GLINT)
        # Shallow waves in the metal grille terminate against the beam.
        h1,h2=h+.079,b.eave-.245
        row.bar(p.m,0,-.147,.5*(h1+h2),w+.16,.128,h2-h1+.016,DUSK)
        count=17 if b.first else 13
        for j in range(count):
            d=w/count
            xj=(j-count//2)*d
            path=[row(xj+.024*v,.02,h1+(h2-h1)*t) for t,v in
                  ((0,-.3),(.315,.71),(.669,-.74),(1,.3))]
            bowed(p.f,path,.617*d,.045,BODY,row.u)


def construct(i):
    b=Level(i)
    copperroof(b)
    guard(b)
    gallery(b)
    windows(b)
    b.epilogue()


if __name__=='__main__':
    for floor in range(5):
        construct(floor)

"""Broken bridge. A dressed outer ring and a lime-coloured, patched lining.

The 120 m includes both ramps. Remains inside the existing survey frame.
"""
import math,random
from math import pi,cos,sin
from stonework import Shell,finish
from masonry import arc,radial,divisions,dress


def palette(B):
    B.ring=.447
    B.rail=finish('断桥 · 矮栏','83776e',.731,4,-71)
    B.echo=finish('断桥 · 退栏','736a62',.786,4,-71)
    B.kerb=finish('断桥 · 压顶','988b7c')
    B.inset=finish('断桥 · 槛下','716358',.783,4,-71)
    B.title=finish('断桥 · 旧款','a49584',.753,4,-71)
    B.jamb=finish('断桥 · 立面柱口','777267',.805,4,-71)
    B.vault=finish('断桥 · 粉灰衬面','c6c3bb',.836,4,60)
    B.repair=finish('断桥 · 灰泥修补','877972',.843,4,60)
    B.breaks=finish('断桥 · 露骨料','716055',.812,4,60)
    B.old=finish('断桥 · 暗券','887b6c',.787,4,59)
    B.wall_colours=[finish('断桥 · '+title,shade,.82) for title,shade in
                    (('檐褐','816a5d'),('细砾','7c6660'),('黄灰','8c7768'),('赤褐','855f55'),
                     ('青灰','746966'),('斑铁','7d645d'),('旧补石','988378'),('白补石','ae9d90'))]
    B.drain=finish('断桥 · 湿篦','534d42',.551,9,-73)
    B.bed=finish('断桥 · 落水槽','3e3b35',.874,4,-73)
    B.hood=finish('断桥 · 藏灯罩','514b44',.53,9)
    B.lamp=finish('断桥 · 暖玻璃','d4bd8a',.62,12,218.)
    B.lichen=finish('断桥 · 缀缝','414935',.88,15,241.)
    B.frond=finish('断桥 · 叶簇','556337',.83,15,241.)


def retouch(shell,c,face,tone,seed,out):
    # Detached corners of the pigment and lime struck back on the bonds.
    # The exposed old blocks have a shallow split face, not an extra card.
    rng=random.Random(round(seed*2001)+out*31)
    corners=[shell.v[i] for i in c]
    x=sum(p[0] for p in corners)*.25
    y=sum(p[1] for p in corners)*.25
    cut=[]
    sel=rng.randrange(4)
    pale=rng.random()<.119
    for i,(a,b,z) in enumerate(corners):
        old=bool(i==sel or (i==(sel+1)%4 and rng.random()<.771))
        r=rng.uniform(.086,.31) if old else rng.uniform(.041,.147)
        strength=rng.uniform(.813,.942) if old else rng.uniform(.904,1.019)
        if old and pale:strength=rng.uniform(1.287,1.517)
        shell.col[c[i]]=tuple(tone*strength*v for v in (1.,1.023,1.047))
        cut.extend(shell.line([(a+(x-a)*r,b+(y-b)*r,z+out*rng.uniform(-.005,.009))],
                              rng.uniform(.936,1.078)*tone))
    shell.stitch(c,cut,face)
    shell.face(cut,face)


def masonry(B):
    rng=random.Random(B.seed+3251)
    widths=[rng.uniform(.73,1.24) for i in range(25)]
    widths[3]*=1.12
    widths[12]=1.21
    for k in (-1,1):
        shell=Shell()
        cuts=[]
        for ix,(a0,b0) in enumerate(divisions(widths)):
            n=7
            a=a0+rng.uniform(.002,.008)/B.r
            b=b0-rng.uniform(.003,.009)/B.r
            colour=rng.uniform(.84,1.073)
            front=B.w+rng.uniform(.023,.054)
            shoulder=rng.uniform(.007,.016)
            whittled=ix in (1,3,8,11,12,13,17,21,22)
            j0=rng.randrange(1,n)
            j1=rng.randrange(1,n)
            loops=[]
            for row in range(3):
                p=[]
                for bank in (0,1):
                    direction=1 if bank==0 else -1
                    for j in (range(n+1) if not bank else range(n,-1,-1)):
                        theta=a+(b-a)*j/n
                        radius=B.r+(B.ring if bank==1 else 0.)
                        knock=rng.uniform(.013,.044) if whittled and j==(j1 if bank else j0) else 0.
                        if row==0:
                            radius+=.002*direction
                            z=B.zskin-.021
                        elif row==1:
                            radius+=.001*direction
                            z=front-shoulder-.003-knock*.69
                        else:
                            tooth=rng.uniform(.73,1.237)
                            radius+=direction*(shoulder*tooth+knock)
                            if j in (0,n):
                                theta+=(1 if j==0 else -1)*(shoulder*tooth+.011*knock)/B.r
                            z=front+rng.uniform(-.0028,.0026)
                        p.append(radial(theta,radius,B.foot,z*k))
                loops.append(shell.line(p,colour*(.836 if row==1 else 1.)))
            shell.stitch(loops[0],loops[1],B.stone)
            shell.stitch(loops[1],loops[2],B.bond)
            for row in (0,2):
                line=loops[row]
                for i in range(n):
                    uv=[(i/n,0),((i+1)/n,0),((i+1)/n,1),(i/n,1)]
                    face=B.old if ix%7 in (3,5) else B.face
                    shell.face([line[i],line[i+1],line[-i-2],line[-i-1]],
                               face if row else B.mortar,uv if row else None)
            if whittled:
                j=loops[-1][j0]
                cuts.append((j,(.002*math.sin(ix+1.5),.002*math.cos(ix),-k*.006)))
        obj=B.put(B.col0,shell,'花石券面 · 磕损与磨圆','m',gn=.522)
        dress(obj,cuts)
    lining(B)


def lining(B):
    # Surface and chipped returns use transverse/radius UV. The cavities
    # are real re-entrant cuts with a floor, no planar stain overlay.
    shell=Shell()
    r=B.r-.006
    n,m=108,29
    span=B.w-.052
    thetas=arc(-pi/2,pi/2,n)
    depths=arc(-span,span,m)
    holes=[(28,38,2,6),(25,29,7,9),(58,65,20,22),(11,14,15,16),(77,80,5,6)]
    rng=random.Random(B.seed+351)
    surface={}
    back={}
    tex={}
    def point(theta,z,d=0.,tone=1.):
        v=shell.line([radial(theta,r+d,B.foot,z)],tone)[0]
        tex[v]=(z/B.w,(theta+pi/2)*r)
        return v
    for i,a in enumerate(thetas):
        for j,z in enumerate(depths):
            if not any(l<i<h and u<j<v for l,h,u,v in holes):
                variation=.032*cos(.729*i+4.123*j)+.018*sin(.14*i-.225*j)
                strength=.917+.102*(abs(z)/span)+variation
                surface[i,j]=point(a,z,rng.uniform(-.0017,.0017),strength)
            back[i,j]=point(a,z,.106,.798)
    def face(ids,mat):
        shell.face(ids,mat,[tex[j] for j in ids],soft=True)
    for i in range(n):
        for j in range(m):
            indices=((i,j),(i+1,j),(i+1,j+1),(i,j+1))
            if not any(l<=i<h and u<=j<v for l,h,u,v in holes):
                face([surface[k] for k in indices],B.vault)
            shell.face([back[k] for k in indices],B.mortar)
    for i in (0,n):
        for j in range(m):
            shell.face([surface[i,j],surface[i,j+1],back[i,j+1],back[i,j]],B.stone)
    for j in (0,m):
        for i in range(n):
            shell.face([surface[i,j],surface[i+1,j],back[i+1,j],back[i,j]],B.stone)
    for l,h,u,v in holes:
        edge=([(i,u) for i in range(l,h)]+[(h,j) for j in range(u,v)]+
              [(i,v) for i in range(h,l,-1)]+[(l,j) for j in range(v,u,-1)])
        theta0=(thetas[l]+thetas[h])*.5
        z0=(depths[u]+depths[v])*.5
        layers=[[surface[ix] for ix in edge],[],[],[]]
        for i,j in edge:
            x,y=(2*i-h-l)/(h-l),(2*j-v-u)/(v-u)
            b=rng.uniform(.549,.875)/math.hypot(x,y)
            for line,factor,depth,tone in zip(layers[1:],(1.,.927,.904),
                    (-.001,.009,.031),(.992,.685,.862)):
                a=theta0+(thetas[i]-theta0)*b*factor
                z=z0+(depths[j]-z0)*b*factor
                line.append(point(a,z,depth,tone*rng.uniform(.891,1.072)))
        for s,(outer,inner) in enumerate(zip(layers,layers[1:])):
            for i in range(len(outer)):
                ids=[outer[i-1],outer[i],inner[i],inner[i-1]]
                mat=(B.vault,B.repair,B.breaks)[s]
                if s==0:face(ids,mat)
                else:shell.face(ids,mat,[tex[k] for k in ids])
        floor=point(theta0,z0,.041,.873)
        line=layers[-1]
        for i in range(len(line)):face([line[i-1],line[i],floor],B.repair)
    B.put(B.col0,shell,'灰泥衬层 · 五处剥蚀深面','m',gn=.573)


def road(B,tiles):
    # Break joints at the crest and each change of grade. Two broad stones on
    # the buried ends, short returns and interlocking bands inside the rail.
    rng=random.Random(B.seed+811)
    w=B.w-.235
    for k in (-1,1):
        for lo,hi in zip(B.cuts,B.cuts[1:]):
            n=2 if lo>B.limit else max(2,round((hi-lo)/.707))
            for j,(x0,x1) in enumerate(zip(arc(lo,hi,n),arc(lo,hi,n)[1:])):
                l=k*(x0+.003)
                r=k*(x1-.003)
                rows=[-w-.004,w+.004]
                if lo<B.limit+.84:
                    offset=(.177 if j%2 else -.304)+rng.uniform(-.067,.061)
                    rows[1:1]=[-2.283+offset,-.849+offset,.852+offset,2.538+offset]
                else:
                    rows.insert(1,rng.uniform(-.251,.286))
                for ia,(z0,z1) in enumerate(zip(rows,rows[1:])):
                    z0+=.003;z1-=.003
                    y0=B.deck(l)
                    y1=B.deck(r)
                    shade=rng.uniform(.952,1.064)
                    if ia in (0,len(rows)-2):shade*=.951
                    profile=[]
                    for depth,inset in ((-.016,0.),(.001,0.),(.006,.005)):
                        profile.append([(l+k*inset,y0+depth,z0+inset),(r-k*inset,y1+depth,z0+inset),
                                        (r-k*inset,y1+depth,z1-inset),(l+k*inset,y0+depth,z1-inset)])
                    tiles.loft(profile,B.slab,shade)


def drains(B):
    # Eight grates per side meet the kerb moulding. Drain centers match
    # westBridge.glsl. The scuppers drop below the walking surface.
    mesh,iron=Shell(),Shell()
    for side in (-1,1):
        for q in (-1,1):
            for d in B.spouts:
                x=q*d
                y=B.deck(x)
                z=side*(B.w-.359)
                ramp=(B.deck(x+.203)-B.deck(x-.203))/.406
                def sill(layer,u,v,z0,z1,low,top,mat):
                    layer.course(x+u,x+v,y+u*ramp,y+v*ramp,z,
                        [(side*r,h) for r,h in [(z0,low),(z1,low),(z1,top),(z0,top)]],mat)
                sill(mesh,-.154,.154,-.091,.122,.005,.009,B.bed)
                for t in (-1,1):
                    sill(iron,t*.151-.009,t*.151+.009,-.096,.096,.004,.016,B.drain)
                    sill(iron,-.146,.146,t*.084-.009,t*.084+.009,.004,.017,B.drain)
                for j in range(-4,5):
                    t=j*.03
                    sill(iron,t-.007,t+.007,-.078,.078,.004,.014,B.drain)
                sill(mesh,-.078,.078,.086,.152,.005,.011,B.bed)
                # A wet underside, with a short offset lip beyond the wall.
                sill(mesh,-.069,.069,.501,.563,-.15,-.126,B.dark)
    B.put(B.col2,mesh,'泄水 · 铁篦底座','d')
    B.put(B.col2,iron,'泄水 · 篦条','f',.0017)


def rail(B):
    from balustrade import nameplate
    for k in (-1,1):
        z=B.zpost*k
        posts,span,skirt,iron,lens=Shell(),Shell(),Shell(),Shell(),Shell()
        for j,x in enumerate(B.cols_x):
            y=B.deck(x)
            bw=.243 if j==0 or j==len(B.cols_x)-1 else .219
            posts.shaft(x,z,[(y-.018,bw,bw),(y+.683,bw,bw),(y+.757,bw-.004,bw-.004),
                         (y+.768,bw-.018,bw-.018)],B.jamb,.992+B.rng.uniform(-.064,.04),corner=.008)
            if j%3==1:
                # Rain cap and shield leave the aperture unobstructed.
                def block(obj,hw,hh,h,a,b,mat):
                    obj.block(x-hw,x+hw,y+h-hh,y+h+hh,z+k*a,z+k*b,mat)
                block(iron,.062,.151,.214,.076,.159,B.hood)
                block(iron,.074,.028,.359,.079,.181,B.hatch)
                block(iron,.070,.009,.092,.113,.175,B.hood)
                block(lens,.043,.109,.219,.156,.162,B.lamp)
                for c in (-1,1):
                    iron.block(x+c*.046-.004,x+c*.046+.004,y+.103,y+.338,
                               z+k*.157,z+k*.172,B.hood)
            if j==len(B.cols_x)-1:continue
            v=B.cols_x[j+1]
            t=B.deck(v)
            length=v-x
            def course(layer,points,mat,shade=1.,inset=.093):
                a=x+inset
                b=v-inset
                low=y+(t-y)*inset/length
                high=t+(y-t)*inset/length
                layer.course(a,b,low,high,z,points,mat,shade)
            course(span,[(-.065,.054),(.065,.054),(.065,.58),(.058,.593),
                        (-.058,.593),(-.065,.58)],B.rail,B.rng.uniform(.894,1.051))
            course(span,[(-.093,.002),(.093,.002),(.093,.086),(.081,.101),
                         (-.081,.101),(-.093,.086)],B.echo,.899)
            course(span,[(-.076,.562),(.076,.562),(.076,.585),(.069,.604),
                         (.021,.609),(-.069,.605),(-.076,.593)],B.rail,1.034)
            course(skirt,[(-.054,.536),(.054,.536),(.078,.551),(.078,.563),
                         (-.078,.563),(-.078,.551)],B.echo)
        for q in (-1,1):
            # Rounded end returns ease down into the original approach line.
            series=[(B.limit,.63),(B.limit+.135,.578),(B.limit+.226,.446),
                    (B.limit+.337,.354),(B.limit+.464,.305),(B.limit+.68,.268)]
            series+=[(a,.268) for a in B.cuts if a>B.limit+.68]
            outline=[]
            for x,h in series:
                y=B.deck(x)
                outline.append([(q*x,y+u,z+v) for u,v in ((.001,-.128),(.001,.128),(h-.018,.128),
                             (h,.107),(h,-.107),(h-.018,-.128))])
            span.loft(outline,B.echo,.936)
        B.put(B.col3,posts,'方柱 · 平帽','s',gn=.41)
        B.put(B.col3,span,'矮栏 · 实心磨石及转头','s',gn=.606)
        B.put(B.col3,skirt,'栏面 · 下收','d')
        B.put(B.col3,iron,'遮雨罩与侧灯框','m',.0021)
        B.put(B.col3,lens,'柱脚灯片','m')
    nameplate(B)
    drains(B)
    growth(B)


def growth(B):
    # Low moss in the seams. Individual small broad leaves break only
    # at the coping. All attachment points are on the real masonry.
    rng=random.Random(B.seed+19)
    for k in (-1,1):
        roots,leaf=Shell(),Shell()
        for x,count in [(1.13,24),(4.724,17),(7.973,33),(-2.028,14),(-9.583,8)]:
            if k>0:x=-x-.412;count//=2
            c=B.deck(x)-.178
            for j in range(count):
                u=x+rng.uniform(-.161,.177)
                y=c-rng.random()**1.8*(.418 if j%5 else .917)
                sw=rng.uniform(.012,.039)
                z=k*(B.w+.018)
                roots.shaft(u,k*(B.w+.008),[(y-.037,sw,.074),(y+.021,sw+.018,.096),
                            (y+.11,sw*.8,.026)],B.lichen,rng.uniform(.848,1.146),.006)
                if y<c-.437 or j%3==1:continue
                for a in range(3):
                    r=rng.uniform(.064,.14)
                    t=(a+.13*rng.random())*2*pi/3.
                    vx,vz=r*cos(t),r*(.55+.409*sin(t))
                    def p(s,w,d):
                        return (u+s*vx-w*vz,y+.047+s*(.043-vz*.53)+d,z+k*(s*vz+w*vx))
                    ring=leaf.line([p(0.,0.,0.),p(.47,-.288,.018),p(1.,0.,-.05),
                                    p(.47,.288,.013),p(.47,0.,.046)],rng.uniform(.793,1.19))
                    for i in range(4):leaf.face([ring[i],ring[(i+1)%4],ring[-1]],B.frond)
        B.put(B.col1,roots,'石隙 · 苔痕','d')
        B.put(B.col1,leaf,'石隙 · 叶片','f',closed=False)

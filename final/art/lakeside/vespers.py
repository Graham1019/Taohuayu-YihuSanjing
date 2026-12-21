"""Jingci. The casting, its yoke, double pendulum and knots share a local datum.

The side profile follows P04. Marks use the existing OFL atlas and are an
illustrative setting, not a reconstructed inscription. Dimensions in metres.
"""
from pathlib import Path
import sys, math
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
from collections import Counter
import numpy as np
CAST=coat("紫铜 · 灰绿铸皮",0x686861,9,2,.55)
INNER=coat("钟腔 · 烟炱与炉皮",0x373a36,9,354,.74)
BEAD=coat("阳线 · 生熟铜",0x82755d,9,350,.315)
ROOT=coat("阴线 · 铜绿",0x383e39,9,351,.69)
WORN=coat("磨亮的唇缘",0xafa37d,9,352,.29)
LIGHT=coat("名号 · 磨铜",0xa79a7c,9,353,.41)
GOLD=coat("回环 · 薄金",0xc59f5b,9,355,.29)
BRUISE=coat("旧撞痕",0x847257,9,356,.35)
SPINE=coat("蒲牢 · 包浆",0x484b40,9,357,.56)
TAIL=coat("悬铃龙 · 脊刺",0x877951,9,358,.38)
WOOD=coat("撞木 · 露出的端面",0x986944,5,-18,.61)
VERMILION=coat("撞木 · 旧漆",0x97301d,6,-18,.41)
CORD=coat("提绳 · 麻",0xb58a54,9,-19,.66)
FERRULE=coat("撞木 · 暗箍",0x361e1c,9,-18,.55)
RING=coat("撞木 · 擦亮箍带",0x946936,9,-18,.31)
RIBBON=coat("撞木 · 红绳",0xb42413,6,-18,.65)
OAK=coat("悬梁",0x46251c,5,359,.63)
FIXED=coat("梁头抱箍",0x39332b,9,360,.52)
YOKE=coat("绳头结",0x816137,9,361,.77)
WAVE=6  # number inferred from near-central crest separation. Not a survey.
CONTACT=.440
RIGHT=1.155
TETHER=3.563
PHI=.0
# r,h,material leaving the row, undulation. The return side continues
# beyond the lip to an independent internal crown.
PYCN=[(.085,2.821,INNER),(.284,2.815,INNER),(.453,2.778,INNER),(.590,2.716,INNER),
      (.703,2.607,INNER),(.77,2.47,INNER),(.808,2.285,INNER),(.849,1.954,INNER),
      (.883,1.543,INNER),(.927,.96,INNER),(.969,.51,INNER),(.986,.32,INNER,.009),
      (1.003,.203,INNER,.037),(1.034,.121,INNER,.066),(1.066,.066,INNER,.075),
      (1.080,.040,INNER,.075),(1.088,.023,BEAD,.075),(1.097,.016,BEAD,.075),
      (1.127,.009,WORN,.075),(1.14,.011,WORN,.075),(1.148,.017,BEAD,.075),
      (1.15,.031,ROOT,.075),(1.148,.042,ROOT,.075),(1.145,.056,SPINE,.074),
      (1.142,.086,SPINE,.072),(1.141,.112,BEAD,.069),(1.143,.119,BEAD,.069),
      (1.140,.125,ROOT,.069),(1.131,.134,ROOT,.068),(1.129,.146,SPINE,.067),
      (1.123,.198,SPINE,.024),(1.115,.272,ROOT),
      (1.12,.278,GOLD),(1.121,.285,GOLD),(1.119,.293,BEAD),
      (1.114,.296,ROOT),(1.105,.302,ROOT),(1.101,.315,CAST),
      (1.085,.420,CAST),(1.077,.478,CAST),(1.065,.574,CAST),(1.041,.765,CAST),
      (1.012,1.036,CAST),(.992,1.31,CAST),(.976,1.570,CAST),(.954,1.85,CAST),
      (.931,2.062,CAST),(.891,2.293,CAST),(.861,2.426,CAST),(.829,2.525,CAST),
      (.785,2.627,CAST),(.734,2.716,CAST),(.68,2.783,BEAD),(.667,2.791,ROOT),
      (.664,2.798,BEAD),(.662,2.808,SPINE),(.628,2.843,SPINE),
      (.583,2.873,BEAD),(.567,2.890,ROOT),(.537,2.899,SPINE),
      (.434,2.949,SPINE),(.305,2.981,SPINE),(.123,3.0,SPINE)]
def casting(a,r,z):
    return V((r*cos(a),r*sin(a),z))
def neck(h):
    shape=[(p[1],p[0]) for p in PYCN if p[2]==CAST]+[(2.783,.68)]
    return float(np.interp(h,*zip(*shape)))

def skin(parent,col):
    o=Clay()
    n=144
    rows=[]
    for i,(r,h,metal,*wave) in enumerate(PYCN):
        pts=[]
        for j in range(n):
            a=j*tau/n
            z=h
            if wave:z-=wave[0]*(.94*cos(WAVE*a)+.06*cos(2*WAVE*a))
            pts.append(casting(a,r,z))
        rows.append(o.ring(pts))
    for i,(r,h,metal,*wave) in enumerate(PYCN[:-1]):
        for j in range(n):
            k=(j+1)%n
            ix=(rows[i][j],rows[i][k],rows[i+1][k],rows[i+1][j])
            if metal==CAST:
                uv=((j/n,h),((j+1)/n,h),((j+1)/n,PYCN[i+1][1]),(j/n,PYCN[i+1][1]))
            else:
                if j==0:
                    b0=0 if i==0 else b1
                    b1=b0+(o.vertices[ix[3]]-o.vertices[ix[0]]).length
                uv=((tau*j/n,b0),(tau*(j+1)/n,b0),(tau*(j+1)/n,b1),(tau*j/n,b1))
            o.face(ix,uv,metal,True)
    for idx,flip in ((0,True),(-1,False)):
        ring=rows[idx][::-1] if flip else rows[idx]
        cap=o.ring([V((0,0,PYCN[idx][1]))])[0]
        for j,q in enumerate(ring):
            ix=(q,ring[(j+1)%n],cap)
            o.face(ix,[o.vertices[v].xy for v in ix],PYCN[idx][2])
    ob=o.make('01 · 六曲钟唇与内外双皮','lakeside/bell-m',col,parent=parent,angle=40)
    ob.shape_key_add(name='原铸口 · basis')
    k=ob.shape_key_add(name='西北唇缘 · 局部磨损')
    for v in k.data:
        p=v.co
        if p.z>.24:continue
        a=atan2(p.y,p.x)
        d=exp(-((p.z-.053)/.047)**2)*(.18+.72*exp(-((a-2.24)/.47)**2))
        p.z+=d*(.0041+.0024*sin(38*a)+.00093*sin(53*a))
        if hypot(p.x,p.y)>1.125:p.xy*=1.-d*.0035
    k.value=.87
    ob['口径_m']=2.3
    ob['z_datum_m']=11.48
    ob['校核']='P04 钟肩与五层环带，波数按正面相邻波峰间距推断。精确吊高待量。'
    return ob

def mouldings(parent,col):
    o=Clay()
    for z,w in [(.782,.011),(1.31,.008),(1.85,.012),(2.293,.009)]:
        section=[]
        for h,r,m in [(-1.4,-.004,ROOT),(-1.1,.002,ROOT),(-.64,.008,BEAD),(-.24,.010,BEAD),
                       (.13,.011,BEAD),(.73,.006,ROOT),(1.02,.005,ROOT),(1.44,-.004,ROOT)]:
            y=z+h*w
            section.append((neck(y)+r,y,m))
        o.spin(section,BEAD,112,cyclic=True)
    # Seamless striker face. Meridian turned about +X.
    o.spin([(.081,1.057,ROOT),(.132,1.064,ROOT),(.135,1.083,BEAD),
            (.129,1.093,ROOT),(.116,1.092,ROOT),(.098,1.097,BRUISE),
            (.09,1.100,BRUISE),(.068,1.103,BRUISE),(.026,1.104,BRUISE)],
            BRUISE,64,origin=Z*CONTACT,axis=X,u=Y)
    for k in range(WAVE):
        a=tau*k/WAVE;v=casting(a,1,0);u=Z.cross(v)
        o.spin([(.044,1.11,SPINE),(.095,1.115,ROOT),(.096,1.127,SPINE),
               (.091,1.135,BEAD),(.085,1.137,BEAD),(.077,1.132,ROOT),
               (.062,1.129,ROOT),(.05,1.131,SPINE)],ROOT,36,origin=Z*.187,axis=v,u=u)
    o.make('02 · 凸弦、圆章与东撞座','lakeside/bell-m',col,parent=parent)

def frets(parent,col):
    loops=Clay()
    # Rectangular broken fret strip. Shorten each chain before a roundel.
    for k in range(WAVE):
        edge=tau/WAVE*k
        for j in range(12):
            x=edge+.09+j*(tau/WAVE-.18)/12
            y=tau/WAVE/12-.18/12
            for path in [[(0,.218),(.30,.218),(.30,.253),(.02,.253),(.02,.273)],
                         [(.30,.237),(.69,.237),(.69,.273),(.43,.273)],
                         [(.69,.257),(1.,.257)],[(.69,.237),(.69,.206),(.95,.206),(.95,.226)]]:
                seg=[casting(x+y*t,1.121-.108*(h-.22),h) for t,h in path]
                loops.twig(seg,.0047,GOLD,6,up=casting(x,1,0))
    loops.make('03 · 六段回纹 | hand chased','lakeside/bell-f',col,parent=parent)
    # The roundels are unlettered pending a verified reading.
    shoulder=Clay()
    for j in range(48):
        a=tau*j/48
        v=casting(a,1.,0)
        u=Z.cross(v)
        shoulder.bead(v*.622+Z*2.841,(.035,.023,.053),SPINE,9,5,
                      axis=(Z-v).normalized(),u=u)
    shoulder.make('04 · 钟肩莲瓣','lakeside/bell-f',col,parent=parent)

def relief(col,parent):
    """Trace four glyphs from the same LXGW atlas used by the course build.

    Each clipped cell is fitted to the actual flared band before extruding
    its side walls, preserving the open counters on 慈 and 禪.
    """
    atlas=Path(__file__).resolve().parents[2]/'assets'/'plaques.png'
    im=bpy.data.images.load(str(atlas))
    im.colorspace_settings.name='Non-Color'
    pixels=np.empty(4*im.size[0]*im.size[1],dtype=np.float32)
    im.pixels.foreach_get(pixels)
    gray=pixels.reshape((im.size[1],im.size[0],4))[:,:,0]
    indices=[(0,0),(1,0),(1,1),(0,1)]
    for k,c in enumerate('淨慈禪寺'):
        j=29+k
        m=Clay()
        y=im.size[1]-(j//2+1)*128
        x=(j%2)*512
        plane=gray[y:y+128,x:x+128]
        size=80
        centres=np.linspace(0,127,size,dtype=np.float32)
        plane=np.stack([np.interp(centres,np.arange(128),r) for r in plane],1)
        plane=np.stack([np.interp(centres,np.arange(128),r) for r in plane],1)
        ori=-tau*(k+1)/4  # retain the four existing compass positions
        def mapat(u,v,t):
            v*=127/(size-1);u*=127/(size-1)
            z=(v-64)*.00318+2.063
            return casting(ori+(u-64)*.00331,neck(z)+t,z)
        # Two-stage bevel around the cast-square surround.
        strip=Clay()
        for d in range(4):
            grid=[]
            for b,h in [(.207,-.003),(.21,.006),(.207,.011),(.199,.013),(.194,.009),(.193,.001)]:
                row=[]
                for w in range(25):
                    u=2*w/24-1
                    a,t=[(u,-1),(1,u),(-u,1),(-1,-u)][d]
                    z=2.062+b*t*.98
                    row.append(casting(ori+b*a,neck(z)+h,z))
                grid.append(row)
            strip.patch(grid,BEAD,soft=True)
        strip.make(f'05.{k+1} · 阳框 {c}','lakeside/bell-d',col,parent=parent)
        boundary={}
        cache={}
        def pt(q):
            if q not in cache:cache[q]=m.ring([mapat(*q,v) for v in [-.0018,.0115]])
            return cache[q]
        # Triangulate each partial cell along a consistent diagonal. The
        # crossing is quantised to a sixteenth texel to keep shared cuts exact.
        def draw(fragment):
            poly=[]
            for a,b in zip(fragment,fragment[1:]+fragment[:1]):
                v,w=plane[a[1],a[0]],plane[b[1],b[0]]
                inside=v>.414
                if inside:poly.append(a)
                if inside!=(w>.414):
                    f=max(1,min(15,round((.414-float(v))/(float(w)-float(v))*16)))/16
                    poly.append(tuple(p+f*(q-p) for p,q in zip(a,b)))
            if len(poly)<3:return
            for a,b in zip(poly,poly[1:]+poly[:1]):
                if (b,a) in boundary:del boundary[b,a]
                else:boundary[a,b]=1
            uv=[(a*.0031,b*.00318) for a,b in poly]
            m.face([pt(a)[1] for a in poly],uv,LIGHT,True)
            m.face([pt(a)[0] for a in poly[::-1]],uv[::-1],ROOT,True)
        for y,x in np.argwhere(np.maximum.reduce([plane[b:b+size-1,a:a+size-1] for a,b in indices])>.414):
            grid=[(int(x)+a,int(y)+b) for a,b in indices]
            if all(plane[v,u]>.414 for u,v in grid):
                draw(grid)
            else:
                draw(grid[:3]);draw(grid[2:]+grid[:1])
        for a,b in boundary:
            length=hypot(b[0]-a[0],b[1]-a[1])*.00312
            m.face((pt(a)[0],pt(b)[0],pt(b)[1],pt(a)[1]),
                   ((0,0),(length,0),(length,.013),(0,.013)),BEAD,False)
        obj=m.make('06 · '+c+' | 合弧铸字','lakeside/bell-d',col,parent=parent)
        obj['glyph']='plaques.png, OFL LXGW WenKai, cell '+str(j)
    bpy.data.images.remove(im)

def dragon(col,parent):
    for side in (-1,1):
        d=Clay();e=Clay()
        # Separate curved straps. Middle opening receives the oak crosspiece.
        head=V((side*.541,0,3.018))
        path=[];thick=[]
        for i in range(22):
            a=i*pi/21
            p=V((side*(.265+.268*cos(a)),.035*side*sin(3*a),2.93+.426*sin(a)))
            path.append(p)
            thick.append(.086+.035*(.5+.5*cos(a)))
        d.twig(path,thick,SPINE,16,up=Y)
        # Compressed muzzle, brow, striated nose and swept horns.
        d.bead(head,(.159,.139,.122),SPINE,18,12)
        d.bead(head+X*(side*.121)-Z*.041,(.142,.104,.063),SPINE,16,10)
        d.bead(head+X*(side*.151)-Z*.094,(.108,.092,.036),SPINE,16,7)
        for b in (-1,1):
            tip=head+V((side*.219,.049*b,-.026))
            e.bead(tip,(.032,.023,.022),BEAD,9,5)
            e.bead(tip+X*(side*.017)+Y*(b*.008)+Z*.014,(.014,.012,.008),ROOT,8,4)
            p=head+V((side*.084,b*.116,.024))
            e.bead(p,(.05,.017,.041),BEAD,12,7)
            e.bead(p+Y*(.014*b),(.028,.019,.025),SPINE,10,7)
            d.twig([p+V((side*.043,0,.017)),p+V((0,b*.011,.043)),
                    p+V((-side*.084,b*.022,.039)),p+V((-side*.193,b*.033,.092))],
                    [.005,.023,.027,.006],SPINE,8)
            d.twig([head+V((side*.029,b*.08,.079)),head+V((-side*.046,b*.116,.147)),
                    head+V((-side*.174,b*.115,.184)),head+V((-side*.219,b*.113,.251))],
                    [.037,.026,.019,.005],TAIL,9)
        for i in range(3,18):
            up=(path[i]-V((side*.265,0,2.93))).normalized()
            d.bead(path[i]+up*thick[i]*.81,(.055,.058,.055),SPINE,9,5)
            e.twig([path[i]+up*.079,path[i]+up*.12,
                    path[i]+up*.151-.034*side*X],[.032,.022,.004],TAIL,7)
        d.make('07 · 双龙 {}'.format(side),'lakeside/bell-d',col,parent=parent)
        e.make('08 · 脊与须 {}'.format(side),'lakeside/bell-f',col,parent=parent)
    d=Clay()
    d.block((0,0,3.62),(.346,8.087,.341),OAK,edge=.016)
    d.block((0,0,3.731),(7.961,.367,.384),OAK,edge=.018)
    d.block((0,0,3.34),(.188,.207,.533),FIXED,edge=.008)
    for y in [-.117,.117]:
        d.block((0,y,3.373),(.187,.029,.463),FIXED,edge=.004)
        for x in [-.061,.061]:
            d.bead(V((x,y*1.115,3.284)),.024,BEAD,11,6)
    d.make('09 · 悬梁与抱箍','lakeside/bell-m',col,parent=parent)

def log(c,p):
    # Rotational surface in the same world frame. This is an independent
    # piece; origin sits on the contact centre of the hardwood end.
    L=Clay();root=V((RIGHT,0,CONTACT))
    section=[(.019,RIGHT,WOOD),(.059,RIGHT+.001,WOOD),(.087,RIGHT+.004,WOOD),
             (.092,RIGHT+.009,WOOD),(.127,1.214,WOOD),(.137,1.241,VERMILION),
             (.138,1.265,VERMILION),(.139,1.356,VERMILION),(.138,1.487,VERMILION),
             (.14,1.885,VERMILION),(.137,2.55,VERMILION),(.14,2.971,VERMILION),
             (.141,3.194,VERMILION),(.137,3.209,VERMILION),(.132,3.218,VERMILION),
             (.121,3.222,WOOD),(.059,3.222,WOOD)]
    def grain(i,a):
        r=(sin(a*11+i*.07)*.084+cos(a*17+i*.09)*.056)
        return (1.+r,.959+r*.86,.878+r*.76)
    L.spin(section,VERMILION,40,origin=Z*CONTACT,axis=X,u=Y,tint=grain)
    for x,w in [(1.255,.01),(1.317,.006),(1.481,.051),(2.976,.051),(3.115,.009),(3.165,.012)]:
        outer=.152 if w>.03 else .146
        L.spin([(.132,x-w,FERRULE),(outer-.0031,x-w,FERRULE),(outer,x-w*.83,RING),
               (outer,x-w*.61,FERRULE),(outer-.001,x+w*.55,RING),
               (outer,x+w*.8,FERRULE),(outer-.0031,x+w,FERRULE),(.132,x+w,FERRULE)],
                RING,32,origin=Z*CONTACT,axis=X,u=Y,cyclic=True)
    for x in (1.481,2.976):
        for j in range(10):
            a=tau*(j+.5)/10.
            L.bead(V((x,.153*cos(a),CONTACT+.153*sin(a))),(.011,.009,.009),RING,8,5)
    head=L.make('10 · 撞木 | end-grain pivot','lakeside/beam-m',c,parent=p,base=root)
    head['part_id']=-18;head['rest_gap_m']=.051;head['draw_m']=.412
    for index,x in enumerate((1.481,2.976)):
        C,L,E=Clay(),Clay(),Clay()
        for s in (-1,1):
            offset=s*.152
            a,b=V((x,offset,CONTACT)),V((x,offset,TETHER))
            # Two straight terminals, anchored at the brass pins. No bent
            # intermediate control point can make the four ropes stretch.
            C.pipe(a,b,.0147,CORD,count=12)
            L.bead(a,(.033,.026,.036),RING,12,7)
            for j in range(7):
                q=a+Z*(.036+.012*j)
                L.spin([(.013,-.006),(.019,-.004),(.021,.001),(.018,.005),(.013,.006)],
                       RIBBON,11,origin=q,cyclic=True)
            E.bead(b,(.036,.034,.035),FIXED,12,7)
            for j in range(5):
                E.spin([(.013,-.006),(.019,-.004),(.021,.001),(.018,.005),(.013,.006)],
                       YOKE,11,origin=b-Z*(.035+.012*j),cyclic=True)
        C.make(f'11.{index+1} · 双绳 | pivot {x}','lakeside/beam-m',c,parent=p,base=X*x+Z*TETHER)
        L.make(f'12.{index+1} · 绞铰与下结','lakeside/beam-d',c,parent=p,base=root)
        E.make(f'13.{index+1} · 梁下绳端','lakeside/bell-d',c,parent=p)
    D=Clay()
    knots=[V((3.11,.11,.436)),V((3.188,.177,.363)),V((3.247,.215,.257)),
           V((3.33,.241,.201)),V((3.461,.209,.167)),V((3.568,.182,.188)),
           V((3.633,.168,.264)),V((3.612,.153,.304)),V((3.563,.15,.285))]
    D.twig(knots,[.026,.02,.019,.018,.016,.017,.021,.016,.007],RIBBON,10)
    D.bead(knots[-4],(.051,.032,.029),RIBBON,10,7)
    for i in range(16):
        w=tau*i/16
        q=knots[-4]+V((cos(w),sin(w),0))*.021
        D.twig([q,q-Z*.033,q+Y*(.027*cos(w))-Z*(.112+.046*sin(5*w))],
               [.0044,.004,.0012],RIBBON,5)
    D.make('14 · 拉绳与绦','lakeside/beam-d',c,parent=p,base=root)

if __name__=='__main__':
    new_file('南屏晚钟 | Jingci · P04')
    frame=group('00 · 标定与枢轴')
    p=datum('WL1 bell | 11.48 m',frame)
    p['east_south']=(-100.894,1504.284)
    p['axis']=(.992,-.126)
    p['source']='P04 © Tyg728, CC BY-SA 4.0. Geometry independently modeled. No image embedded.'
    p['uncertainty']='钟钮背面、撞座纹样和绳结未获正射证据，保留可调构件。'
    for x in (1.481,2.976):datum('悬点',frame,(x,0,TETHER),.154)
    datum('接触面 | x=1.104',frame,(1.104,0,.440))
    col=group('01 · 铸件与撞座')
    skin(p,col);mouldings(p,col);frets(p,col)
    relief(group('02 · 合弧铸字'),p)
    dragon(group('03 · 吊钮'),p)
    log(group('04 · 活动撞木'),p)
    save_file(workspace()/'JingciBell.blend',(4.62,-6.24,.762),(.806,0,1.65),47.)

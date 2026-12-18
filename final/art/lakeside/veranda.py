"""YH-03. Cantilevered balcony on the lakeside gable.
Metres about the wall foot, X along front, -Y to the water, Z up.
Perpendicular depth is an estimate. See tools/studio/balcony.py.
"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *

L,R,D,E=-4.190,5.320,1.200,9.255
TL,TR,U=-2.636,3.604,10.092
posts=[-3.513,.325,4.163]
pd=.914
walk=5.889
cm=(L+R)*.5
width=R-L
fascia=coat('檐口 · 水椹线',0x412b23,5,451,.5)
spruce=coat('松木 · 陈漆',0x472d23,5,452,.7)
ash=coat('顺檐枋',0x624132,5,452)
shade=coat('旧瓦泥',0x70372e,7,453,.83)
red=[coat('红瓦 / '+str(n),g,7,454,.69) for n,g in enumerate(
    (0xa04530,0x983725,0x984531,0xab452e,0x913b28,0x9e4328,0x8f3925))]
crest=coat('搭接筒瓦',0x9b452f,7,455,.57)
flashing=coat('泛水 · 氧化铅皮',0x565446,9,456)
chun=coat('石灰刷底',0xcac7b7,8,457,.72)
white=coat('灰白罩面 · 木',0xd9d4bf,6,458,.61)
wear=coat('汀石',0x9f9a89,4,459,.74)
putty=coat('青灰勒脚',0x716a59,4,459,.66)
bronze=coat('铸花 · 铁黑',0x393834,9,460,.55)
stove=coat('铁结 · 黄锈',0x593c2c,9,460,.67)
nail=coat('钉 · 旧漆',0x85614a,9,461,.42)
mix=random.Random(51697)
def point(x,d,z):return V((x,-d,z))
def put(stock,code,name,c,p):return stock.make(name,'lakeside/awning-'+code,c,parent=p)
def floor(p):
    c=group('01 · 托臂与阳台')
    slab=Clay();trim=Clay();cornice=Clay();fin=Clay()
    span=posts[-1]-posts[0]+.318
    depth=1.052
    slab.block(point(.325,depth*.5-.016,walk-.104),(span,depth+.032,.208),chun,edge=.008)
    trim.block(point(.325,depth,walk-.127),(span+.072,.086,.107),white,edge=.012)
    trim.block(point(.325,depth+.037,walk-.159),(span+.05,.057,.024),wear,edge=.004)
    trim.block(point(.325,depth+.018,walk-.068),(span+.039,.071,.026),white,edge=.005)
    for j in range(14):
        a=.325+span*((j+.5)/14-.5)
        trim.block(point(a,.583,walk+.014),(span/14-.005,.902,.035),wear,edge=.004,
                   tex=(mix.random()*1.32,mix.random()))
    for x in posts:
        # Three plaster brackets, with a double reverse bevel at the throat.
        outline=[(-.033,5.694),(1.042,5.694),(1.042,5.513),(.962,5.507),(.891,5.528),
            (.852,5.517),(.817,5.47),(.681,5.461),(.591,5.416),(.485,5.347),(.39,5.244),
            (.34,5.155),(.322,5.093),(.283,5.046),(.168,5.046),(.164,4.981),(-.033,4.981)]
        cornice.carved([point(x,d,h) for d,h in outline],X,.256,chun)
        trim.block(point(x,.464,5.67),(.296,1.061,.113),white,edge=.012)
        trim.block(point(x,.139,5.085),(.272,.295,.084),wear,edge=.009)
        trim.block(point(x,.239,5.142),(.296,.236,.048),chun,edge=.008)
        for s in (-.121,.121):
            fin.twig([point(x+s,d,h+.062) for d,h in outline[7:15]],.018,white,count=7)
    put(slab,'s','勒脚线 · 通长',c,p);put(trim,'m','压边与露台石板',c,p)
    put(cornice,'m','灰塑托臂',c,p);put(fin,'d','边棱',c,p)
def posts_and_rails(p):
    c=group('02 · 白木柱与花铁')
    frames=Clay();trim=Clay();top=Clay();bar=Clay();scroll=Clay();pins=Clay()
    for x in posts:
        frames.block(point(x,pd,7.456),(.215,.192,3.247),white,edge=.009)
        for z,w,h in ((5.963,.254,.104),(6.046,.231,.029),(8.852,.241,.047),(8.953,.273,.132)):
            trim.block(point(x,pd,z),(w,w-.016,h),chun,edge=.005)
        trim.block(point(x,pd,9.018),(.35,.313,.072),spruce,edge=.005)
        for sign in (-1,1):
            for z in (5.974,8.941):
                pins.pipe(point(x+.068*sign,pd+.074,z),point(x+.068*sign,pd+.142,z),.012,nail,count=8)
    # The inner void of each small ring stays open. A second frame in depth
    # gives the side returns a distinct reveal against the bright wall.
    def bay(start,end,count):
        run=end-start;section=run.length/count;axis=run.normalized()
        normal=axis.cross(Z)
        def r(t,z,y=0):return start+axis*t+Z*z+normal*y
        for z,w,h,m in [(6.048,.127,.069,chun),(6.846,.162,.111,white)]:
            top.beam(r(0,z),r(run.length,z),w,h,m,edge=.008)
            trim.beam(r(0,z-.051),r(run.length,z-.051),w*.79,.042,wear,edge=.004)
        for v in [6.105,6.754]:
            bar.beam(r(0,v),r(run.length,v),.041,.029,bronze)
        for k in range(count):
            mid=(k+.5)*section
            x=mid-section*.5
            bar.beam(r(x,6.08),r(x,6.777),.033,.027,bronze,edge=.002)
            # A vertical fleur-de-lis joint passes between neighbouring cells.
            a,b=.399*section,.161
            centre=r(mid,6.431)
            pts=[centre+a*axis*cos(tau*j/16)+b*Z*sin(tau*j/16) for j in range(17)]
            for u,v in zip(pts,pts[1:]):
                bar.beam(u,v,.026,.021,bronze,across=normal)
            for s in (-1.,1.):
                z=6.431+s*.242
                bar.beam(r(mid,6.431+s*.155),r(mid,6.431+s*.327),.029,.027,bronze)
                scroll.spin([(.023,-.018),(.038,-.012),(.043,0),(.032,.016),(.015,.033)],stove,10,
                    origin=r(mid,z),axis=normal,u=axis)
                for j in (-1.,1.):
                    path=[(.49,.036),(.438,.051),(.363,.097),(.28,.154),(.204,.193),(.107,.218),
                          (.055,.248),(.128,.286),(.264,.28),(.335,.249),(.278,.232),(.213,.242)]
                    vecs=[r(mid+section*j*u,6.431+s*v,.004) for u,v in path]
                    scroll.twig(vecs,.012,bronze,count=5,up=normal)
                    pins.bead(vecs[-1],.016,stove,6,4)
                    lead=[(.486,.168),(.465,.139),(.367,.127),(.274,.115)]
                    scroll.twig([r(mid+section*j*u,6.431+s*v,-.004) for u,v in lead],.0095,bronze,count=5,up=normal)
            if k%2:
                trim.beam(r(x,5.892),r(x,6.032),.115,.146,chun,edge=.007)
    for l,r in zip(posts,posts[1:]):bay(point(l,pd,0),point(r,pd,0),8)
    for x in (posts[0],posts[-1]):bay(point(x,.041,0),point(x,pd,0),2)
    for item,k,name in [(frames,'s','三根受力柱'),(top,'m','白漆横栏与端回'),(trim,'m','柱脚 · 柱头 · 腰线'),
                        (bar,'d','铸铁开孔'),(scroll,'f','卷草与八角结'),(pins,'f','钉与钩头')]:
        put(item,k,name,c,p)


def roof(p):
    c=group('03 · 挑檐与红瓦')
    beam=Clay();lip=Clay();deck=Clay();eaves=Clay();purlin=Clay();capping=Clay()
    def P(x,d,z):return point(x,d,z)
    # Two exact top corners are picked back from the exported fascia.
    lip.block(P(cm,D-.054,E-.057),(width,.108,.114),fascia)
    for y,s,w,d,m in [(E-.021,D+.007,.036,.043,spruce),(E-.108,D-.031,.057,.049,ash),
                      (E-.148,D-.06,.024,.031,flashing)]:
        eaves.block(P(cm,s,y),(width-.023,d,w),m,edge=.005)
    for x in [L,R]:
        beam.block(P(x+.063*(1 if x==L else -1),D*.5,E-.068),(.126,D,.094),spruce,edge=.008)
    # Under boarding, inset across the bevel of the drip.
    deck.block(P(cm,.516,9.157),(width-.167,1.106,.084),spruce,edge=.006)
    beam.block(P(cm,pd,9.046),(width-.193,.184,.147),ash,edge=.008)
    for i in range(30):
        x=cm+(.5+i-15)*(width-.24)/30.
        purlin.block(P(x,.568,9.082),(.069,1.122,.104),spruce,edge=.005,
                     tex=(mix.uniform(.2,.8),mix.uniform(.05,.9)))
    for x in posts:
        for s in (-1,1):
            purlin.beam(P(x,pd,8.797),P(x+s*.395,pd,9.031),.073,.064,spruce,edge=.006)
            if s>0:purlin.beam(P(x,pd,8.809),P(x,pd-.498,9.098),.114,.089,ash,edge=.006)
            purlin.block(P(x+s*.277,pd,8.942),(.152,.105,.057),spruce,edge=.004)
    # Hip faces are cut against the actual rake. The horizontal flashed
    # joint behind the peak is let into the existing wall 12 mm.
    low=[P(L,D,E),P(R,D,E),P(R,-.012,E),P(L,-.012,E)]
    high=[P(TL,-.012,U),P(TR,-.012,U)]
    def surface(verts,thick=.036):
        if (verts[1]-verts[0]).cross(verts[2]-verts[0]).z<0:verts=verts[::-1]
        deck.sweep([[v-thick*Z for v in verts],verts],shade,caps=3)
    surface(low[0:2]+high[::-1])
    surface([low[1],low[2],high[1]])
    surface([low[3],low[0],high[0]])
    for a,b in [(low[0],high[0]),(low[1],high[1])]:
        beam.pipe(a,b,.076,crest,count=10)
        u=(b-a).normalized()
        m=11
        across=Z.cross(u).normalized()
        v=u.cross(across)
        for j in range(m):
            t=j/m;s=(j+1)/m+.009
            base=a.lerp(b,t);tip=a.lerp(b,s)
            # A nested half-round cap is continuous along each of the hips.
            rows=[]
            for point0,r in ((base,.109),(base+u*.021,.11),(base+u*.026,.097),(tip,.092)):
                outline=[]
                for side in range(9):outline.append(point0+r*(v*sin(side*pi/8)+across*cos(side*pi/8)))
                for side in range(8,-1,-1):outline.append(point0+(r-.017)*(v*sin(side*pi/8)+across*cos(side*pi/8)))
                rows.append(outline)
            capping.sweep(rows,mix.choice(red))
    eaves.block(P((TL+TR)*.5,.031,U+.042),(TR-TL+.103,.073,.148),flashing,edge=.004)
    eaves.beam(P(TL,.124,U-.016),P(TR,.124,U-.016),.19,.029,flashing,edge=.005)
    for stock,lod,title in [(deck,'s','望板与坡底'),(lip,'s','两端读点 · 滴水前沿'),(beam,'m','抱檐枋与脊'),
                   (eaves,'m','覆铅皮 · 滴水'),(purlin,'d','斜撑与出椽'),(capping,'d','脊帽')]:
        put(stock,lod,title,c,p)
    tile=Clay();tails=Clay()
    # The three pitches are independent. Tiles stay aligned down the
    # pitch as the rows shorten toward the wall. Cropped edges tuck under
    # a hip cap, never extending into the air on the other side.
    def lay(parallel,rise,lo,hi,slopeLo,slopeHi,n,courses):
        e=parallel.normalized();pitch=(hi-lo)/n
        length=(rise(0)-rise(1)).length
        def clip(poly,fun):
            out=[]
            for a,b in zip(poly[-1:]+poly[:-1],poly):
                da,db=fun(a),fun(b)
                if da*db<0:out.append(a.lerp(b,da/(da-db)))
                if db>=0:out.append(b)
            return out
        def fit(poly):
            poly=clip(poly,lambda q:q.x-lo-q.y*slopeLo)
            return clip(poly,lambda q:hi+q.y*slopeHi-q.x)
        def pointAt(q):return e*q.x+rise(q.y)+Z*q.z
        def add(poly,mat):
            clipped=fit(poly)
            if len(clipped)<3:return
            space=[pointAt(p) for p in clipped]
            ids=tile.ring(space)
            tile.face(ids,[(q.x,(q.y*length+q.z*.621)) for q in clipped],mat)
        for j in range(courses):
            t0=j/courses+.0015;t1=min(1.,(j+1)/courses+.003)
            for k in range(n):
                mid=lo+pitch*(.5+k)
                tint=mix.choice(red)
                rows=[]
                for t,z in [(t0,.003),(t0,.025),(t1,.005)]:
                    row=[]
                    for u,y in [(-.496,.0),(-.351,.017),(-.26,.019),(-.117,.002),
                                (.17,0),(.305,.003),(.387,.018),(.496,.015)]:
                        row.append(V((mid+pitch*u,t,z+y)))
                    rows.append(row)
                for a,b in zip(rows,rows[1:]):
                    for i in range(7):add([a[i],a[i+1],b[i+1],b[i]],tint)
                for s in [0,-1]:
                    a,b=rows[1][s],rows[2][s]
                    side=[a,b,b-Z*.004,rows[0][s]]
                    # Map the side rim in a distinct metric UV patch.
                    side=fit(side[::-1] if s==0 else side)
                    if len(side)>2:tile.face(tile.ring([pointAt(q) for q in side]),
                                                    [(q.y*length,q.z) for q in side],shade)
                if j==0:
                    a,b=pointAt(rows[0][0]),pointAt(rows[0][-1])
                    tails.beam(a-Z*.004,b-Z*.004,.019,.012,shade,edge=.002)
    lay(X,lambda t:P(0,D-(D+.012)*t,E+(U-E)*t),L,R,TL-L,TR-R,51,5)
    # At either side the low edge runs perpendicular to the main one.
    for s,x,y in [(-1,L,TL),(1,R,TR)]:
        if s==1:lay(Y,lambda t:P(x+(y-x)*t,0,E+(U-E)*t),-D,.012,D+.012,0,7,6)
        else:lay(-Y,lambda t:P(x+(y-x)*t,0,E+(U-E)*t),-.012,D,0,-D-.012,7,6)
    put(tile,'d','三面逐垄挂瓦',c,p);put(tails,'f','沿口瓦舌',c,p)

def main(out):
    new_file('常宅 · 临水雨篷')
    p=datum('山墙面局部坐标',group('00 · 原立面与可变雨篷'))
    p['eave']=(L,R,D,E)
    p['fixed_front']=(-1350.74045,16.216,-904.08076)
    p['plan']='以下两幅的雨篷和立柱共同约束。主体、背湖山墙、镜头保持原位。'
    p['inferred']='前檐出挑 1.20 m，柱心出墙 0.914 m。右端与斜向背脊仍有残差。'
    p['views']='_K1A1601 6960 × 4640 / _K1A1604 4262 × 5683'
    floor(p);posts_and_rails(p);roof(p)
    save_file(out/'WestFacing.blend',(-6.964,-13.823,10.744),(.256,-.383,7.767),51.)
if __name__=='__main__':main(workspace())

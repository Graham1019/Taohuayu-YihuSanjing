"""Jiuyao flagstones. Keep the surveyed turns, both floors and the crest.
Local x follows the lower pavilion stair, south points to the right on ascent.
The stock is in metres, elevation relative to its 184.166 m platform."""
from pathlib import Path
import csv,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
Y0=184.166
D0=183.613
tracks=[]
bank=[]
for r in csv.reader(Path(__file__).with_name('bankcuts.csv').open()):
    if r[0]=='turn':tracks.append(tuple(map(float,r[1:])))
    if r[0]=='cut':bank.append([.001*int(i) for i in r[2:]])
def pt(x,s,h=Y0):return V((x,-s,h-Y0))
def flatten(p):return V((p.x,p.y,0))
def terrain(p):
    x=(p.x+18.)*4;y=(51.-p.y)*4
    i,j=int(x),int(y)
    if not 0<=i<120 or not 0<=j<220:raise ValueError(p)
    def a(v):return v[i]+(v[i+1]-v[i])*(x-i)
    return a(bank[j])+(a(bank[j+1])-a(bank[j]))*(y-j)-Y0
def stone(n,c,k=4,i=441,r=.81):return coat(n,c,k,i,r)
block=tuple(stone('手凿灰麻 '+str(i+1),v) for i,v in enumerate([0x858078,0x767672,0x8c897c,0x79766b,0x817c73]))
flags=tuple(stone('踏石 '+str(i+1),v,3,442) for i,v in enumerate([0x9b978c,0xa09d95,0x979891,0x8b8a83,0x959185]))
damp=stone('暗沟 · 湿石',0x4c4d44,4,444,.51)
edge=stone('踏鼻 · 磨面',0xaca896,4,442,.65)
gorge=stone('沟眼',0x282922,4,444)
grate=stone('护栅 · 旧铁',0x5a4c3f,9,444,.64)
chalk=stone('断口 · 晶粒',0x938676,4,441)
fill=stone('夯土坡脚',0x625340,2,443)
pocket=stone('青苔 · 岸缝',0x4c4c2b,15,443)
pebble=[stone('碎石 '+str(i),v,15,443) for i,v in enumerate([0x847869,0x655b51,0x685f52,0x706e5e,0x6f6153])]
rng=random.Random(4464)
un=rng.uniform
def dress(m,verts,tint,depth=.19,bev=.007,grain=0.):
    # Infer the bevel from a scalar setback along each side. Four independent
    # corners allow water to drain across the uphill shoulder of a single block.
    ids=[i for i in range(4)]
    a,b,c,d=verts
    if (b-a).cross(c-a).z<0:verts=verts[::-1]
    centre=sum(verts,V())/4
    ring=[]
    for i,v in enumerate(verts):
        q=verts[i-1]-v;r=verts[(i+1)%4]-v
        amount=bev*un(.81,1.23)
        ring.extend([v+q.normalized()*amount,v+r.normalized()*amount])
    raw=[p-Z*depth for p in ring]
    girdle=[p-Z*bev for p in ring]
    lid=[p+(centre-p).normalized()*bev for p in ring]
    m.sweep([raw,girdle,lid],tint,tex=(un(.1,1.54),grain))
def strip(m,start,end,w,high,thick,tint,b=.004):
    m.beam(start+Z*high,end+Z*high,w,thick,tint,edge=b,tex=(un(.1,.98),un(.18,.61)))
def scatter(m,p,r,base=None,depth=.62):
    if base is None:base=terrain(p)
    a=un(0,tau);u=cos(a)*X+sin(a)*Y;v=Z.cross(u)
    pos=flatten(p)+Z*base
    n=rng.randint(4,7);skew=un(-.23,.23);w=un(.5,1.)
    rows=[]
    for size,h in [(.713,-.46),(1.,.15),(.703,.71),(.44,.849)][:4 if r>.087 else 3]:
        row=[]
        for i in range(n):
            t=tau*(i+.11*h)/n
            rr=size*un(.87,1.21)
            row.append(pos+r*((rr*cos(t)+skew*h)*u+w*rr*sin(t)*v+depth*(h+un(-.103,.12))*Z))
        rows.append(row)
    m.sweep(rows,rng.choice(pebble),soft=r>.074)
def granite(seg,v,extra=.0):
    # The last traverse crosses a wedge of the undressed terrain. Keep it.
    if seg>=5:return max(v.z+.011,terrain(v)+.029)+extra
    return v.z+.004+extra
def serpent(parent):
    p=[pt(*xyz) for xyz in tracks]
    ats=[flatten(b-a).normalized() for a,b in zip(p,p[1:])]
    miter=[Z.cross(ats[0])]
    for i,j in zip(ats,ats[1:]):
        cross=Z.cross(i+j).normalized()
        miter.append(cross/cross.dot(Z.cross(i)))
    miter.append(Z.cross(ats[-1]))
    # The last OSM point is under the sill. The exposed trail joins the
    # leading tread; the last part of its deck stays beneath the head stones.
    for i in range(6):
        gallery=group('1%d · 山路与披水'%i)
        slab=Clay();side=Clay();chips=Clay()
        start,end=p[i:i+2]
        u=ats[i];right=Z.cross(u)
        left,rightend=miter[i:i+2]
        if i==5:
            # Terminate on an oblique joint across the original centreline.
            end=start.lerp(end,.736)
            rightend=right
        L=flatten(end-start).length
        n=round(max(abs(end.z-start.z)/.136,L/(.618 if i!=5 else .47)))
        for j in range(n):
            r0=j/n;r1=(j+1)/n
            a=start.lerp(end,r0);b=start.lerp(end,r1)
            back=left.lerp(rightend,r0)
            fore=left.lerp(rightend,r1)
            mid=(a+b)*.5
            def edgepoint(tick,w,Offset=0.):
                if tick==0:v=a+back*w+u*Offset
                else:v=b+fore*w-u*Offset
                if i<3:v.z=mid.z
                v.z=granite(i,v)
                return v
            z=un(-.003,.003)
            pieces=[(-.706,.706)] if j%3!=1 else [(-.706,-.127),(-.119,.706)]
            for lo,hi in pieces:
                pts=[edgepoint(f,s,.005)+z*Z for f,s in ((0,lo),(1,lo),(1,hi),(0,hi))]
                dress(slab,pts,rng.choice(flags),.159,.0087,j*.06)
            # A slightly proud edging in coarser, rougher stone.
            for e in (-1,1):
                o=un(.832,.867)*e
                corners=[edgepoint(f,s,.006)+Z*un(-.004,.008) for f,s in ((0,e*.714),(1,e*.714),(1,o),(0,o))]
                dress(slab,corners,rng.choice(block),.249,.008,j*.037)
                # Crossfall into a narrow bed of rubble, dropping into the
                # real terrain. The outer edge dies below the terrain.
                rows=[]
                for k in range(3):
                    t=k*.5;row=[]
                    for f in (0,1):
                        q=edgepoint(f,e*(.816+t*.386),-.004)
                        q.z=(1-t)*(q.z-.064)+t*(terrain(q)-.061)
                        row.append(q)
                    rows.append(row)
                side.patch(rows,fill,flip=e<0)
                # Loosen the deposit as it leaves the side stones. The thicker
                # downhill embankment collects larger fragments in pockets.
                groove=.5+.26*sin(14.7*r0+e+4.2*i)+.24*cos(41.*r0+7.34*e)
                cnt=int((4 if i<5 else 9)*groove*un(.76,1.91))
                for _ in range(cnt):
                    t=un(.064,.946);w=un(.872,1.345)
                    r=un(.018,.055)*(.74+.84*groove)
                    v=edgepoint(0,e*w).lerp(edgepoint(1,e*w),t)
                    bc=terrain(v)
                    tt=(w-.816)/.386
                    bc=max(bc,(1.-tt)*(v.z-.064)+tt*(bc-.061))
                    scatter(chips,v,r,bc-.116*r)
            # Recessed bedding seen in the joints. Terminate in the bank.
            pts=[edgepoint(f,s,-.006)-.103*Z for f,s in ((0,-.805),(1,-.805),(1,.805),(0,.805))]
            dress(side,pts,rng.choice(block),.506,.012)
        for clay,code,name in [(slab,'m','踏步与坡肩'),(side,'s','垫层与压脚'),(chips,'d','脚石')]:
            clay.make(name,f'lakeside/grade-{i}-{code}',gallery,parent=parent)
    return p[5].lerp(p[6],.736),ats[-1]
def apron(parent,start,axis):
    c=Clay();spray=Clay();foundation=Clay();d=Clay()
    col=group("20 · 转折与踏步")
    left=Z.cross(axis)
    end=pt(-3.906,-.29,D0)
    breakpoints=[0.,.287,.64,1.]
    def station(t,k):
        a=start+left*(k*.854)
        # Carry the irregular contour into the new landing.
        a.z=granite(5,a)
        b=end+Y*(k*.934)
        v=a.lerp(b,t)
        v.z=max(terrain(v)+.03,v.z)
        return v
    for j,(t0,t1) in enumerate(zip(breakpoints,breakpoints[1:])):
        for e,f in [(-1.,-.039),(-.03,1.)]:
            seat=[station(t,w) for t,w in [(t0+.003,e),(t1-.003,e),(t1-.003,f),(t0+.003,f)]]
            dress(c,seat,rng.choice(flags),.142,.008,j*.37)
        p=[station(t,w)-.103*Z for t,w in [(t0,-.99),(t1,-.99),(t1,.99),(t0,.99)]]
        # Surveyed crossfall is substantial here. The right hand heel,
        # including the angled corner, must reach the terrain as well.
        dress(foundation,p,block[1],max(.594,max(v.z-terrain(v) for v in p)+.172),.013)
        for k in [-1,1]:
            row=[station(t,k*w)-.038*Z for t,w in [(t0+.006,1.),(t1-.006,1.),(t1-.006,1.18),(t0+.006,1.18)]]
            dress(c,row,rng.choice(block),.223,.009)
            bedding=[station(t,k*w)-.204*Z for t,w in [(t0,.969),(t1,.969),(t1,1.104),(t0,1.104)]]
            dress(foundation,bedding,block[3],max(.16,max(v.z-terrain(v) for v in bedding)+.16),.006)
            for _ in range(17):
                t=un(t0,t1);w=un(1.14,1.39)
                q=station(t,w*k)
                scatter(spray,q,un(.023,.095))
    # Four rises over the original 1.217 m span. A lip is made of stone;
    # the toe and each staggered joint are in the actual mesh.
    x0=-3.906
    x1=-2.689
    span=(x1-x0)/4.
    rise=(Y0-D0)/4.
    frame=.29*Y
    for j in range(4):
        z=D0+(j+1)*rise
        stem=pt(x0+span*j,-.29,z)
        middle=(-.247,.38,-.094,.217)[j]
        for l,r in ((-.931,middle-.004),(middle+.004,.931)):
            w=r-l
            pos=stem+Y*(l+r)*.5
            c.block(pos+X*(span*.5-.009)-Z*.042,(span+.006,w,.084),rng.choice(flags),edge=.008)
            c.block(pos+X*.084-Z*.127,(.145,w-.006,.104),rng.choice(block),edge=.0048)
            # Two manually dressed tool lines under the lip.
            for h in [.031,.052]:
                d.beam(pos-X*.013-Y*(w*.5-.022)-Z*h,pos-X*.013+Y*(w*.5-.022)-Z*h,
                       .0038,.0043,edge if h==.031 else block[3],edge=.00074)
        bottom=min(terrain(stem+Y*v) for v in (-.926,.926))-.136
        back=stem.z-.077
        height=back-bottom
        foundation.block(stem+X*(.5*span+.048)-Z*(.077+.5*height),(span+.015,1.855,height),block[3],edge=.003)
    # Separate, inclined cheek courses with an actual open water channel
    # outside the treads. This is not an invisible boat channel.
    for k in (-1,1):
        for j in range(3):
            a,b=j/3+.003,(j+1)/3-.003
            def o(t,e,h):
                return pt(x0+(x1-x0)*t,-.29-k*e,D0+(Y0-D0)*t+h)
            def rect(l,r,z):return [o(t,e,z) for t,e in ((a,l),(b,l),(b,r),(a,r))]
            dress(c,rect(.918,1.085,.146),block[2],.175,.009)
            blockbed=rect(.897,1.253,-.203)
            dress(foundation,blockbed,block[4],max(.287,max(v.z-terrain(v) for v in blockbed)+.133),.006)
            dress(foundation,rect(.922,1.075,-.018),block[4],.211,.006)
            dress(c,rect(1.079,1.253,-.096),damp,.139,.004)
            dress(c,rect(1.213,1.306,-.036),block[1],.55,.006)
            for t in (a+.026,a+.112,a+.198,a+.284):
                strip(d,o(t,1.06,-.025),o(t,1.248,-.025),.016,0,.022,grate,.002)
        # Scupper is U-shaped at the low end, with a course of rough
        # stone extending down into the sampled slope under both sides.
        drain=pt(-3.957,-.29-k*1.158,D0-.096)
        c.block(drain-Z*.05,(.189,.208,.098),damp,edge=.005)
        for offset in (-1.,1.):
            c.block(drain+Y*.091*offset+Z*.019,(.189,.038,.047),block[3],edge=.003)
        # Narrower, recessed stem wall. Battered facing below it.
        for j in range(8):
            q=pt(x0+(x1-x0)*j/7,-.29-k*1.262)
            bc=terrain(q)
            top=D0-Y0+(Y0-D0)*j/7-.166
            foundation.block(flatten(q)+Z*(.5*(top+bc)-.072),
                          (.181,un(.094,.111),top-bc+.174),rng.choice(block),edge=.007)
        for course in range(9):
            x=x0-.062
            while x<x1-.018:
                width=min(x1-x,un(.382,.607)*(.631 if x==x0-.062 and course%2 else 1.))
                if x1-x-width<.135:width=x1-x
                pts=[]
                for dx,e in [(.003,1.246),(width-.003,1.246),(width-.003,1.389),(.003,1.389)]:
                    y=D0+(Y0-D0)*(x+dx-x0)/(x1-x0)-.166-course*.191
                    if e>1.3:e+=un(.0,.016)+course*.013
                    pts.append(pt(x+dx,-.29-k*e,y))
                if max(v.z-terrain(v) for v in pts)>-.14:
                    dress(foundation,pts,rng.choice(block),.185,.011,x*.82)
                x+=width
        for _ in range(106):
            q=pt(un(-4.32,-2.73),-.29-k*un(1.295,1.677))
            scatter(spray,q,un(.024,.081))
    # Bond the downstream edge into two courses of split rock. Recess a
    # wet, dark splash bed under each short spout and on its exposed axis.
    for k in (-1,1):
        heel=pt(x0,-.29-k*1.16,D0-.118)
        for j in range(4):
            p=heel-X*(.063+.079*j)+Y*(k*.058*j)
            top=max(terrain(p)+.022,heel.z-.127*j-.06)
            if top<terrain(p)+.039:break
            foundation.block(flatten(p)+Z*(top-.147),(.277,.28,.282),
                         block[j%len(block)] if j==0 else damp,edge=.017)
        for j in range(5):
            p=heel-Y*(k*.052)+X*.182-Z*(.124+.19*j)
            if p.z+.033<terrain(p):break
            foundation.block(p,(.395,.221,.187),block[j%len(block)],edge=.008)
        # Splayed end walls return toward the spout. Bed joints follow
        # the landing grades. Avoid floating headers and open basal slots.
        for course in range(7):
            divs=[0.,.171,.398,.632,.824,1.] if course%2 else [0.,.233,.487,.758,1.]
            for a,b in zip(divs,divs[1:]):
                hi=1.169+.019*course+un(-.009,.01)
                points=[]
                for t,w in ((a+.002,1.048),(b-.002,1.048),(b-.002,hi),(a+.002,hi)):
                    p=station(t,k*w)
                    p.z-=.227+.179*course
                    points.append(p)
                if max(v.z-terrain(v) for v in points)<-.086:continue
                dress(foundation,points,rng.choice(block),.174,.007,a*.223)
        for j in range(4):
            a=heel+Y*(k*.155)+X*.054-Z*(.231+.184*j)
            if a.z+.128<terrain(a):break
            foundation.block(a,(.281,.273,.178),rng.choice(block),edge=.009)
    for mesh,tag,name in [(c,'m','斜缝踏石与镶边'),(foundation,'s','阶下圬工'),(d,'f','鼻线槽口与铸铁'),
                          (spray,'d','排水消能卵石')]:
        mesh.make(name,'lakeside/pilgrim-'+tag,col,parent=parent)
def underpin(parent):
    col=group('21 · 依坡驳石')
    courses=Clay();stones=Clay()
    # Dress exposed plinth, with bonded corners. The original deck and
    # inner retaining wall remain structurally continuous under this skin.
    for i in range(4):
        side=[-X,Y,X,-Y][i]
        axis=Z.cross(side)
        base=side*(2.6895 if not i%2 else 1.9295)
        w=1.942 if not i%2 else 2.681
        runs=[(-w,-1.),(1.51,w)] if i==0 else [(-w,w)]
        for a,b in runs:
            for j in range(6):
                x=a
                while x<b-.014:
                    dx=min(un(.42,.753)*(1 if x!=a or j%2 else .526),b-x)
                    if b-x-dx<.19:dx=b-x
                    centre=base+axis*(x+dx*.5)
                    y=-.227-.199*j
                    x+=dx
                    if y<terrain(centre)-.108:continue
                    corner=[]
                    for h,v in [(-1,-1),(1,-1),(1,1),(-1,1)]:
                        protrusion=.051 if v<0 else un(.069,.099)
                        corner.append(centre+axis*h*(dx*.5-.004)+side*protrusion*v+Z*y)
                    dress(courses,corner,rng.choice(block),un(.187,.198),.006,j*.314)
            for j in range(int((b-a)*15)):
                q=base+axis*un(a,b)+side*un(.065,.332)
                scatter(stones,q,un(.036,.138))
    courses.make('转角与台基脚石','lakeside/pilgrim-m',col,parent=parent)
    stones.make('坡脚','lakeside/pilgrim-d',col,parent=parent)
def main(out):
    new_file('九曜山 · 上亭山路')
    p=datum('亭心 | WL1',group('00 · 地形与测站'))
    p['datum']=(-792.946,184.166,2472.59793)
    p['unit']=(.64433294,-.7647451)
    p['uncertainty']='步幅、砌法与排水构造是依地形的估计。保留 OSM 折点与原台面，并在步行测试中沿中心线往返。'
    p['heights']='bankcuts.csv 是沿用地形在局部 25 厘米采样的毫米读数。'
    start,axis=serpent(p)
    apron(p,start,axis)
    underpin(p)
    save_file(out/'PavilionWalk.blend',(-7.8,-3.68,2.512),(-3.23,.1,-.51),43.)
if __name__=='__main__':main(workspace())

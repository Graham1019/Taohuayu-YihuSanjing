"""Three Pools · O10 and D06/07/08. True five-port cavity, six upper windows."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
from math import asin

STONE=coat('Sun-bleached stone | 暖灰石',0xc8b48b,4,46,.77)
CLASP=coat('Stone collar | 压脖',0xb59d77,4,46,.76)
GREEN=coat('Wet ledge | 苔衣',0x897756,4,46,.54)
LIP=coat('Reveal | 火门倒棱',0xb39671,4,-46,.8)
DARK=coat('Soot | 烟熏',0x725739,4,-46,.87)
FLAME=coat('Wick light | 焰心',0xffda9e,12,246,.9)
TONGUE=coat('Flame | 焰舌',0xff951e,12,246,.9)
BRASS=coat('Wick cup | 灯盘',0x937046,9,-1,.44)
TALLOW=coat('Tallow | 黄蜡',0xe3b079,8,-1,.59)

def weather(a,z,concave=1):
    s=1+.044*cos(a*5-8*z)+.047*cos(3*a+z)+.028*cos(12*a+48*z)
    line=ease(max(0,min(1,(.209-z+.025*sin(6*a)+.022*cos(19*a))/.194)))
    return tuple((concave*s*(1-w*line)) for w in (.435,.382,.536))

def body(p,col,div=16,steps=9):
    """A single closed skin. Join longitude seams and bridge inside to outside
    at both necks. Metric UV islands end at the backs of the bevels."""
    c=Clay();n=div*4
    def square(j):
        t=2*(j%div)/div-1
        return ((1,t),(-t,1),(-1,-t),(t,-1))[j//div]
    box=[(x*pi/5,y*.9) for x,y in map(square,range(n))]
    rays=[(cos(tau*j/n-pi/4),sin(tau*j/n-pi/4)) for j in range(n)]
    # Preserve the projected open area while sharpening the peach apex.
    lobes=[(max(1-abs(x)*2.5,0)**2,(x*y*y)**2) if y>0 else (0.,0.) for x,y in rays]
    sum_area=lambda d:sum(lobes[i][d]*(rays[i-1][0]-rays[(i+1)%n][0]) for i in range(n))
    q=sum_area(0)/sum_area(1)
    rays=[(x,y+.088*(s-w*q)) for (x,y),(s,w) in zip(rays,lobes)]
    seam={};ends=[{},{}]
    for k in range(5):
        meridian=tau*k/5
        prev=None
        # Plot a profile through the lip, tapered bore and the inner soot bevel.
        stations=[(i/steps,.46,.106,STONE) for i in range(steps,0,-1)]
        stations+=[(0.,r,w,t) for r,w,t in [
           (.460,.106,STONE),(.459,.100,STONE),(.4565,.095,LIP),(.450,.089,LIP),
           (.445,.086,LIP),(.426,.0845,DARK),(.404,.088,DARK),(.398,.092,DARK),(.395,.100,DARK)]]
        stations += [(i/steps,.395,.100,DARK) for i in range(1,steps+1)]
        lengths=[0.]*n
        for layer,(t,r,w,paint) in enumerate(stations):
            row=[]
            for j,((alpha,lat),(x,y)) in enumerate(zip(box,rays)):
                h=asin(y*w/r)
                a=asin(x*w/(r*cos(h)))
                lon=meridian+(a+(alpha-a)*t)
                h=h+(lat-h)*t
                # Soft edge wear, held back from any seam. The closed inner
                # shell and throat remain circular in projection.
                patina=.33*cos(9*lon-12*h)+.26*cos(11*lon+23*h)+.4*sin(25*lon+7*h)
                size=r+min(.0027,max(0.,r-.44))*(.43+.57*t)*patina
                if t==1:size=r
                d=V((sin(lon)*cos(h),-cos(lon)*cos(h),sin(h)))
                v=d*size+Z*.84
                key=(round(lon%tau,7),round(h,7),r)
                if t==1:
                    key=(round(cos(lon),7),round(sin(lon),7),round(h,7),r)
                if t==1 and key in seam:i=seam[key]
                else:
                    i=c.ring([v])[0]
                    c.tints[i]=weather(lon,v.z,.994+.043*patina)
                    if t==1:seam[key]=i
                if t==1 and abs(abs(h)-.9)<.00001:
                    ends[h>0].setdefault(round(atan2(d.y,d.x),6),{})[r]=i
                row.append(i)
            if prev is not None:
                next_lengths=[s+(c.vertices[f]-c.vertices[b]).length for s,f,b in zip(lengths,row,prev)]
                # Use the meridian distance for V. Scale U by local radius
                # at the bore so the lip carries the same grain as its flanks.
                for j in range(n):
                    i=(j+1)%n;u0=j*.60/n;u1=(j+1)*.60/n
                    c.face((prev[j],prev[i],row[i],row[j]),
                        [(u0,lengths[j]),(u1,lengths[i]),(u1,next_lengths[i]),(u0,next_lengths[j])],
                        previous_paint,True)
                lengths=next_lengths
            prev=row;previous_paint=paint
    for side,end in enumerate(ends):
        loops=[end[a] for a in sorted(end)]
        assert len(loops)==5*div,len(loops)
        for a,b in zip(loops,loops[1:]+loops[:1]):
            ids=[a[.46],b[.46],b[.395],a[.395]]
            if not side:ids.reverse()
            c.face(ids,[c.vertices[i][:2] for i in ids],DARK)
    import bmesh
    ob=c.make('10 · 五孔连壁 | 0.92 m','lakeside/moon-s',col,parent=p,angle=41)
    bm=bmesh.new();bm.from_mesh(ob.data)
    assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
    assert bm.calc_volume(signed=True)>0
    assert len(bm.verts)-len(bm.edges)+len(bm.faces)==-10
    bm.free()

def base(p,col):
    c=Clay()
    # The uppermost lip just clears the normal water plane. Uneven scour
    # below this ring is real geometry, not part of the water shader.
    def edge(v,i,a):
        w=.45*sin(7*a)+.23*sin(13*a+.7)+.32*cos(22*a)
        d=(v-Z*v.z).normalized()
        return v+d*w*.009+Z*(.003*w if i>1 else 0.)
    c.spin([(.747,-2.81),(.716,-.193),(.709,-.06),(.7,-.021),
        (.692,-.004),(.684,.003),(.663,.009),(.585,.013),(.388,.015)],GREEN,80,adjust=edge)
    profile=[(.407,.008),(.45,.023),(.458,.049),(.462,.068),(.456,.082),
             (.451,.097),(.449,.167),(.452,.213),(.462,.226),(.461,.232),(.451,.243),
             (.442,.267),(.421,.309),(.399,.34),(.368,.371),(.341,.395),
             (.319,.401),(.322,.409),(.328,.417),(.325,.425),(.311,.43),
             (.311,.442),(.322,.448),(.324,.457),(.32,.467),(.305,.486),(.279,.503)]
    def sculpt(v,i,a):
        h=v.z;u=a*12+.081*sin(3*a)
        part=sin(pi*min(1.,max(0.,(h-.233)/.169)))
        tongue=ease(max(0.,.5+.5*cos(u)))
        amount=part**.7*(.016*tongue+.002*cos(2*u)-.004)*(.91+.14*sin(3*a+1.6))
        return v+(v-Z*h).normalized()*amount
    c.spin(profile,STONE,120,adjust=sculpt,tint=lambda i,a:weather(a,profile[i][1]))
    c.make('11 · 吃水与束腰 | 实心底座','lakeside/moon-s',col,parent=p)
    d=Clay();rng=random.Random(1816)
    # Paired tendrils incised along the lower roll. Stroke ends dive into stone.
    curls=[(.003,.125),(.021,.137),(.033,.161),(.054,.187),(.082,.192),(.101,.177),
           (.105,.151),(.091,.132),(.068,.131),(.055,.144),(.061,.159),(.076,.162),(.082,.150)]
    for j in range(12):
        a=tau*j/12
        for sign in [-1,1]:
            pts=[];rs=[]
            for n,(x,z) in enumerate(curls):
                f=min(1.,min(n,len(curls)-1-n)*.64)
                w=a+sign*x/.45
                h=z+.0017*rng.uniform(-1,1)
                r=.445+.007*f
                pts.append(V((r*cos(w),r*sin(w),h)))
                rs.append(.002+(.006+rng.uniform(-.001,.001))*f)
            d.twig(pts,rs,CLASP,8)
    d.make('12 · 水际卷草','lakeside/moon-d',col,parent=p)


def neck(p,col):
    c=Clay()
    c.spin([(.283,1.178),(.316,1.197),(.34,1.206),(.347,1.214),(.387,1.227),
       (.405,1.236),(.412,1.247),(.413,1.261),(.408,1.272),(.398,1.279),
       (.382,1.296),(.332,1.319),(.243,1.347),(.215,1.358)],CLASP,64)
    c.spin([(.237,1.332),(.241,1.361),(.239,1.385),(.245,1.392),(.245,1.398),
            (.237,1.407),(.217,1.412)],STONE,6,soft=False)
    # Each reveal has tiny chamfers on the four corners.
    # End rings at adjacent hex sides use identical corner coordinates.
    joins={}
    for i in range(6):
        a=tau*i/6
        side=V((cos(a),sin(a),0));out=V((side.y,-side.x,0))
        prev=None;length=0.
        for k,(w,r,b,t,f,material) in enumerate([
                (.1085,.217,1.408,1.547,.007,STONE),
                (.060,.217,1.419,1.535,.004,STONE),
                (.056,.213,1.422,1.531,.003,CLASP),
                (.052,.207,1.425,1.528,.003,CLASP),
                (.05,.152,1.427,1.526,.003,CLASP),
                (.053,.144,1.423,1.53,.003,CLASP),
                (.072,.144,1.408,1.547,.004,CLASP)]):
            if k in (0,6):f=.008
            corners=[(-w,b),(w,b),(w,t),(-w,t)]
            coords=[]
            for j,(x,z) in enumerate(corners):
                before,after=corners[j-1],corners[(j+1)%4]
                A=(x+f*((before[0]-x)/(2*w)),z+f*((before[1]-z)/(t-b)))
                B=(x+f*((after[0]-x)/(2*w)),z+f*((after[1]-z)/(t-b)))
                M=(x,z) if k in (0,6) else ((A[0]+B[0])*.5,(A[1]+B[1])*.5)
                coords.extend([A,M,B])
            pts=[]
            for x,z in coords:
                if k in (0,6) and abs(x)==w:
                    # One indexed corner for both sides, calculated just
                    # once in double precision before conversion to float.
                    j=(i+(x>0))%6
                    key=(r,j,z)
                    if key not in joins:
                        a0=tau*(j-.5)/6
                        joins[key]=c.ring([V((r*sin(a0),-r*cos(a0),z))])[0]
                    pts.append(joins[key])
                else:
                    pts.append(c.ring([x*side+out*(sqrt(.75)*r)+Z*z])[0])
            if prev:
                for j in range(len(pts)):
                    q=(j+1)%len(pts)
                    a0,a1=prev[j],prev[q]
                    ids=(a0,a1,pts[q],pts[j])
                    d=(c.vertices[a0]-c.vertices[a1]).length
                    l=(c.vertices[a0]-c.vertices[pts[j]]).length
                    c.face(ids,[(0,length),(d,length),(d,length+l),(0,length+l)],prevMat)
                length+=.013
            prev=pts;prevMat=material
    c.spin([(.215,1.537),(.232,1.544),(.244,1.555),(.269,1.563),(.278,1.578),
       (.342,1.592),(.356,1.602),(.358,1.629),(.352,1.642),(.339,1.653),
       (.236,1.688),(.157,1.712)],CLASP,6,soft=False)
    c.make('13 · 六角小龛与压顶','lakeside/moon-s',col,parent=p,angle=48)

    g=Clay()
    profile=[(.136,1.701,0),(.155,1.715,.002),(.17,1.733,.004),
        (.202,1.781,.009),(.211,1.806,.011),(.213,1.826,.012),(.205,1.864,.011),
        (.193,1.882,.01),(.178,1.898,.008),(.154,1.913,.005),(.126,1.919,.003),
        (.117,1.923,0),(.119,1.93,0),(.115,1.936,0),(.108,1.94,0),
        (.127,1.951,.003),(.153,1.989,.006),(.16,2.012,.008),(.159,2.035,.007),
        (.144,2.068,.006),(.111,2.094,.004),(.075,2.125,.002),(.059,2.151,0),
        (.052,2.193,0),(.046,2.285,0),(.052,2.314,0),(.045,2.32,0)]
    def rib(v,i,a):
        lobe=(.35+.65*cos(8*a))+.12*cos(16*a)
        return v-(v-Z*v.z).normalized()*(profile[i][2]*lobe)
    g.spin([s[:2] for s in profile],STONE,64,adjust=rib,tint=lambda i,a:weather(a,profile[i][1],.961))
    g.make('14 · 瓜棱宝顶 | 2.32 m','lakeside/moon-s',col,parent=p)

def lamp(p,col):
    c=Clay()
    c.spin([(.095,.49),(.081,.515),(.043,.546),(.051,.558),(.108,.576),
            (.119,.593),(.117,.604),(.107,.608),(.097,.598),(.055,.587)],BRASS,24)
    c.spin([(.043,.574),(.043,.693),(.041,.782),(.038,.793),(.022,.784)],TALLOW,18)
    c.twig([(0,0,.776),(0,0,.804),(.002,0,.822)],.004,DARK)
    c.spin([(.005,.806),(.011,.812),(.017,.821),(.0178,.831),(.015,.842,TONGUE),
            (.01,.858,TONGUE),(.0057,.871,TONGUE),(.0011,.899,TONGUE)],FLAME,14,
           adjust=lambda v,i,a:v+X*max(0.,.196*(v.z-.838)))
    c.make('15 · 窥孔内的灯盘与灯芯','lakeside/moon-m',col,parent=p)

if __name__=='__main__':
    new_file('三潭印月 | 五孔石灯')
    col=group('00 · 轴线与水位')
    p=datum('WL1 | 水平面 Z=0',col)
    p['evidence']='O10, D06/07/08. 2.32 m above water. D=0.92 m.'
    p['uncertainty']='枯水与常水标差、孔肩、灯盏形制和三塔各自的近景风化不可定量，允许独立修形。'
    for i,a in enumerate([j*tau/5 for j in range(5)]):
        datum(f'视线 {i+1}',col,(.58*sin(a),-.58*cos(a),.84),.06)
    base(p,group('01 · 水际'))
    body(p,group('02 · 圆腹'))
    neck(p,group('03 · 颈与顶'))
    lamp(p,group('04 · 灯'))
    save_file(workspace()/'ThreePools.blend',(.656,-5.87,1.39),(0,0,1.147),46.)

"""Blender study of the Red Carp Pool. Forward along +X, left +Y, height +Z."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *
from pondpaint import canvas,attach

scale=Finish('锦鳞 · 九层手绘色',0xf5e8ce,17,.285,0)
tissue=coat('鳍 · 薄膜',0xfce0b8,17,1,.34)
iris=coat('虹膜 · 黄铜色',0xe0b563,17,2,.24)
glass=coat('瞳仁 · 漆黑',0x1e1922,17,2,.17)
socket=coat('眼眶',0x583529,17,2,.28)
pearl=coat('眼缘亮边',0xffedcc,17,2,.31)
whisker=coat('口须',0xf1c790,17,2,.46)
lip=coat('唇瓣',0xf8a478,17,2,.42)
mouth=coat('口腔',0x672d30,17,2,.51)
spine=coat('鳍迹 · 硬棘',0xdf9359,17,3,.39)
# x, lateral radius in Y, dorsal and belly height in Z. Stations line up
# with the five moving collision discs in Life.cpp. Metres per unit fish.
cross_sections=[
 (-.357,.005,.019,-.011),(-.347,.013,.029,-.023),(-.318,.022,.034,-.029),
 (-.281,.025,.037,-.031),(-.257,.0272,.041,-.033),(-.197,.047,.059,-.046),
 (-.124,.056,.088,-.068),(-.041,.074,.105,-.099),(.016,.084,.114,-.113),
 (.103,.094,.124,-.118),(.169,.101,.127,-.117),(.228,.105,.119,-.109),
 (.263,.103,.109,-.104),(.279,.102,.105,-.1),(.291,.099,.102,-.099),
 (.303,.100,.098,-.097),(.336,.094,.086,-.092),(.377,.085,.072,-.079),
 (.401,.076,.058,-.071),(.427,.064,.044,-.062),(.449,.049,.023,-.05),
 (.466,.031,.007,-.042),(.477,.017,-.006,-.033),(.481,.008,-.011,-.029)]
def profiles(lod):
    rows=list(map(V,cross_sections))
    dense=[]
    for i,p in enumerate(rows[:-1]):
        dense.append(p)
        if lod==0:
            a,b=rows[max(i-1,0)],rows[min(i+2,len(rows)-1)]
            q=rows[i+1];d=(q.x-p.x)
            m0=(q-a)*(d/(q.x-a.x));m1=(b-p)*(d/(b.x-p.x))
            dense.append((p+q)*.5+(m0-m1)*.125)
    dense.append(rows[-1])
    if lod==2:dense=dense[::2]+[dense[-1]]
    return dense

def fish_body(lod):
    out=Clay()
    n=(48,26,12)[lod];rings=[]
    for x,w,top,low in profiles(lod):
        row=[]
        for j in range(n):
            a=tau*j/n;h=-cos(a)
            # Broad shoulders at the gill cover, sharper taper either
            # side of the dorsal and caudal spines. No painted silhouette.
            g=exp(-((x-(.283+.026*h))/.018)**2)
            radius=w*(1.+.062*h+.046*g)*(1.-.061*h**4)
            if x>.23:radius*=1.-.046*exp(-((x-.378)/.033)**2-((h-.281)/.163)**2)
            y=radius*sin(a)
            z=(top+low)*.5+h*(top-low)*.5
            row.append(V((x,y,z)))
        rings.append(out.ring(row))
        if len(rings)<2:continue
        l,r=rings[-2:];u0=(out.vertices[l[0]].x+.376)/.878;u1=(x+.376)/.878
        for j in range(n):
            k=(j+1)%n
            out.face((l[j],l[k],r[k],r[j]),
                     ((u0,j/n),(u0,(j+1)/n),(u1,(j+1)/n),(u1,j/n)),scale,True)
    for side,q in enumerate([rings[0][::-1],rings[-1]]):
        m=sum((out.vertices[j] for j in q),V())/n
        i=out.ring([m])[0]
        for j,k in zip(q,q[1:]+q[:1]):
            ids=(i,j,k)
            out.face(ids,[(.025+.941*side+out.vertices[t].y*.29,.498+(out.vertices[t].z-m.z)*.54)
                          for t in ids],scale,True)
    return out

def sensors(lod):
    out=Clay()
    n=[16,9,6][lod]
    # Sculpted, inset iris disks. No pure white emitters in the cornea.
    for s in (-1,1):
        p=V((.379,.0774*s,.018))
        d=V((.255,s,.34)).normalized()
        out.bead(p,(.022,.019,.010),socket,n,6 if not lod else 4,axis=d)
        if lod<2:
            out.bead(p+d*.0043,(.019,.0174,.0095),iris,n,5,axis=d)
            out.bead(p+d*.0104+X*.0015,(.0128,.0134,.0062),glass,n,5,axis=d)
            if not lod:
                out.bead(p+d*.0145+X*.006+Z*.005,.0024,pearl,8,4)
                out.bead(V((.432,.037*s,.027)),(.0045,.0035,.0027),socket,8,4)
        if lod<2:
            out.twig([(.452,.036*s,-.024),(.451,.049*s,-.028),(.438,.061*s,-.044),
                      (.403,.089*s,-.059),(.391,.098*s,-.061)],
                     [.0052,.0042,.0036,.0019,.00065],whisker,7 if not lod else 4)
            out.twig([(.472,.019*s,-.023),(.472,.037*s,-.025),(.464,.051*s,-.037)],
                      [.0029,.0018,.0006],whisker,5)
    centre=V((.474,0,-.021))
    if lod<2:
        # Open lips with recessed mouth. The interior faces inward.
        for angle in [-.08]:
            d=V((cos(angle),0,sin(angle)))
            q=Clay()
            out.spin([(.020,-.008),(.022,-.002),(.018,.007),(.013,.0125),
                      (.009,.009),(.008,.004),(.011,-.003),(.016,-.007)],
                     lip,n+6,origin=centre,axis=d,u=Y,cyclic=True)
            out.bead(centre+X*.006,(.010,.011,.0021),mouth,n,4,axis=X,u=Y)
    return out
def spline(knots,t):
    n=len(knots)-1;j=min(int(t*n),n-1);f=t*n-j
    a,b,c,d=[V(knots[i]) for i in (max(0,j-1),j,j+1,min(n,j+2))]
    return b+.5*f*(c-a+f*((2*a-5*b+4*c-d)+f*(-a+3*b-3*c+d)))

def membrane(out,lod,root,rim,offset,rays,thickness=.009):
    # Variable-thickness paired skins. All perimeter edges are closed;
    # ribs taper into the translucent trailing fan instead of thin quads.
    m,n=((5,rays*2),(3,max(5,rays)),(1,max(4,rays//2)))[lod]
    normal=V(offset).normalized()
    def F(x,y,side):
        p=spline(root,y);q=spline(rim,y)
        ripple=cos(y*tau*rays)
        draft=.0078*sin(x*pi)*sin(.24+y*2.36)+.0019*ripple*x**1.31
        depth=thickness*(1.-x)**1.53+.00084
        # At high detail the individual rays form a scalloped terminal edge.
        return p.lerp(q,x+.0068*ripple*x**3)+normal*(draft+side*depth*.5)
    # Match local normal to winding for all fin orientations.
    orientation=(F(.51,.55,0)-F(.51,.45,0)).cross(F(.56,.5,0)-F(.46,.5,0)).dot(normal)
    surfaces=[]
    for side in [1,-1]:
        rings=[]
        for i in range(m+1):
            ids=out.ring([F(i/m,j/n,side) for j in range(n+1)])
            rings.append(ids)
            for j,idx in enumerate(ids):
                q=.83+.107*i/m+.046*cos(tau*rays*j/n)
                out.tints[idx]=(q+.035,q,q-.008)
            if not i:continue
            for j in range(n):
                k=j+1
                f=(rings[i-1][j],rings[i-1][k],ids[k],ids[j])
                st=(((i-1)/m,j/n),((i-1)/m,k/n),(i/m,k/n),(i/m,j/n))
                if side*orientation<0:f=f[::-1];st=st[::-1]
                out.face(f,st,tissue,True)
        surfaces.append(rings)
    def border(a):
        return a[0][:-1]+[r[n] for r in a[:-1]]+a[-1][:0:-1]+[r[0] for r in a[:0:-1]]
    front,back=map(border,surfaces)
    for j in range(len(front)):
        k=(j+1)%len(front)
        q=(front[k],front[j],back[j],back[k])
        if orientation<0:q=q[::-1]
        out.face(q,((1,.5),(1,1),(.986,1),(.986,.5)),tissue)
    if not lod:
        for j in range(rays+1):
            t=j/rays
            path=[F(x,t,1) for x in (.02,.22,.46,.69,.92)]
            out.twig(path,[.00155,.00133,.001,.00075,.00034],spine,4)

def fins(lod):
    tail=Clay()
    membrane(tail,lod,[(-.32,0,-.023),(-.325,0,.005),(-.32,0,.026)],
        [(-.514,.005,-.119),(-.49,.002,-.078),(-.45,0,-.032),(-.434,.003,.002),
         (-.451,.007,.043),(-.488,.009,.084),(-.535,.006,.131)],
         Y,18,.012)
    wing=Clay()
    for s in [-1,1]:
        membrane(wing,lod,[(.268,s*.089,-.022),(.23,s*.087,-.04),(.191,s*.081,-.053)],
            [(.132,s*.193,-.058),(.071,s*.197,-.071),(.061,s*.163,-.076),(.098,s*.133,-.073),(.13,s*.103,-.072)],
            Z,10,.0081)
        membrane(wing,lod,[(.026,s*.043,-.079),(-.028,s*.037,-.082)],
            [(-.086,s*.119,-.103),(-.121,s*.095,-.112),(-.096,s*.052,-.102)],
            Z,6,.0054)
    dorsal=Clay()
    membrane(dorsal,lod,[(.169,0,.119),(.053,0,.111),(-.066,0,.091),(-.191,0,.046)],
        [(.103,.001,.159),(.046,.003,.152),(-.074,.004,.132),(-.162,.007,.093),(-.224,.004,.067)],
        Y,18,.0092)
    membrane(dorsal,lod,[(-.104,0,-.065),(-.188,0,-.041)],
        [(-.195,.005,-.099),(-.229,.004,-.079),(-.211,.001,-.049)],Y,6,.006)
    return (tail,wing,dorsal)

def build(dst):
    scene=new_file('花港 · 游鲤')
    scene['pose']='Neutral. GLSL and CPU discs share the original phase, speed and axial envelope.'
    scene['unit_length']='1 unit before the original per-animal scale. Nose +X. Heights +Z.'
    canvas()
    base=group('00 · 身轴 | body')
    pivot=datum('游动原点 · 体长乘实长',base)
    for j,x in enumerate((-.259,-.178,.013,.199,.375)):
        datum('防叠体积 %02d'%j,base,(x,0,0),.036).parent=pivot
    for lod in range(3):
        col=group(['10 · 池边 | near','20 · 群游 | middle','30 · 隔水 | far'][lod])
        key=f'lakeside/carp-{lod}'
        body=fish_body(lod).make('01 躯干 · 侧线',key,col,parent=pivot,angle=70)
        hide_proxies(body,lod)
        if not lod:
            attach(body.data.materials[0])
            body.shape_key_add(name='Basis')
            key1=body.shape_key_add(name='颊囊 · 微张')
            for v in key1.data:
                v.co.y*=1+.022*exp(-((v.co.x-.296)/.033)**2)
            key1.value=.42
        for name,mesh in zip(('02 眼口与两对触须','03 双叉尾鳍','04 胸鳍与腹鳍','05 背鳍与臀鳍'),
                             (sensors(lod),*fins(lod))):
            ob=mesh.make(name,key,col,parent=pivot,angle=68)
            hide_proxies(ob,lod)
    for name,eye in [('背俯',(0,-.02,1.56)),('侧后',(-1.06,-1.172,.38)),('鳍底',(.29,-.97,-1.05))]:
        camera(base,name,eye,(0,0,0),46)
    save_file(dst/'Carp.blend',(.74,-1.47,.73),(0,0,0),55)
if __name__=='__main__':build(workspace())

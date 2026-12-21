"""Broken streamside blocks between the Su Causeway facings and shore."""

from math import sin,cos,pi
from atelier import Sheet,V,smooth
LABELS={'heel':'趾石 · 立面残角','cleave':'嵌石 · 斜断面','tread':'层石 · 错边'}
KEYS=list(LABELS)
EVIDENCE='Su causeway bank at mapped zero elevation. Existing grade and ramp retained. Breakage is interpretive.'
# Chipped footprints, anticlockwise in the bedding plane, with a sculpted
# upper and lower lip. Local X crosses the walking axis. Local Y faces land.
FOOT={
 'heel':[(-.309,-.096),(-.226,-.231),(-.171,-.248),(.118,-.267),(.273,-.187),(.312,.072),(.192,.246),(-.194,.241),(-.287,.142)],
 'cleave':[(-.391,-.171),(-.244,-.308),(.036,-.251),(.166,-.309),(.395,-.147),(.352,.183),(.227,.278),(-.081,.326),(-.33,.222),(-.404,.097)],
 'tread':[(-.499,-.078),(-.408,-.226),(-.231,-.291),(-.008,-.242),(.127,-.253),(.338,-.296),(.529,-.027),(.442,.148),(.327,.252),(-.034,.329),(-.338,.303),(-.463,.229)]}
# Elevation, relative erosion, slip along shore, slip across slope, tint.
STRATA={
 'heel':[(-.411,.819,.033,.011,.618),(-.392,.948,-.003,-.011,.691),(-.242,.987,-.018,-.027,.789),
         (-.098,.963,-.029,-.013,.871),(.034,1.,-.032,.006,.934),(.211,.911,.003,.019,.958),
         (.247,.862,.007,.03,.816),(.261,.894,.009,.031,.991),(.368,.891,.024,.046,.934),
         (.411,.617,.027,.071,1.),(.434,.413,.041,.087,1.018)],
 'cleave':[(-.289,.78,.043,.045,.721),(-.25,.893,.007,.029,.823),(-.152,.949,-.019,.004,.87),
           (-.016,.981,-.068,-.022,.919),(.034,.918,-.059,-.038,.946),(.049,.797,-.067,-.012,.784),
           (.07,.948,-.072,-.013,.923),(.091,.96,-.054,-.026,.967),(.188,.934,.007,.002,1.),
           (.32,.827,.066,.079,1.),(.347,.56,.105,.092,1.074)],
 'tread':[(-.206,.761,-.015,-.026,.562),(-.164,.928,-.024,-.053,.672),(-.131,.949,-.014,-.043,.742),
          (-.092,.918,.024,.001,.858),(-.041,.827,.027,.014,.791),(-.027,.978,.01,-.025,.867),
          (-.009,1.,.018,-.043,.991),(.086,.996,.029,-.011,.962),(.145,.924,.047,.021,.978),
          (.18,.871,.059,.038,1.021),(.188,.624,.11,.083,1.056)]}

def create(name,lod,root,materials):
    sheet=Sheet(15)
    n=KEYS.index(name)
    color=V(((.487,.461,.389),(.432,.418,.387),(.467,.481,.441))[n])
    raw=FOOT[name]
    count=len(raw)
    outline=[]
    # Deliberately stagger a pair of fine chisel passes on vertical arrises.
    for i,v in enumerate(raw):
        a,b,c=[V(raw[l%count]) for l in [i-1,i,i+1]]
        for t in ((-.217,-.042,.101,.487) if lod==0 else (-.11,.114) if lod==1 else (.0,)):
            q=b.lerp(a if t<0 else c,abs(t))
            outline.append((i+t,q))
    use=list(range(11)) if lod==0 else [[0,2,3,5,6,7,8,9,10],[0,3,5,7,9,10],[0,3,8,10],[0,6,10]][lod-1]
    if lod==4:outline=outline[::2]
    size=len(outline)
    rows=[]
    for l in use:
        height,scale,sx,sy,tone=STRATA[name][l]
        ring=[]
        for i,(x0,y0) in outline:
            a=2*pi*i/count
            gouge=.029*cos(3*a+7.23*height)+.011*sin(7*a-6.71*height)
            z=height+(.129,-.176,.117)[n]*x0+.163*y0+.012*sin(4.47*a+1.995*n)
            q=V((sx+x0*(scale+gouge),sy+y0*(scale+gouge),z))
            tint=color*tone*(.987+.81*gouge+.023*sin(4*a))
            moss=.564*smooth(.074,.254,z)*smooth(.08,.84,cos(3*a+.728*n))
            ring.append(sheet.v(q,tint.lerp(V((.227,.28,.139)),moss),part=241.))
        rows.append(ring)
    for a,b in zip(rows,rows[1:]):
        for i in range(size):
            j=(i+1)%size
            sheet.face(a[i],a[j],b[j]);sheet.face(a[i],b[j],b[i])
    for k in (0,-1):
        center=sum((V(sheet.p[idx]) for idx in rows[k]),V((0.,0.,0.)))/size
        center.z+=(-.042 if k==0 else .023)
        mid=sheet.v(center,color*(1.061 if k else .562),part=241.)
        for i in range(size):
            a=rows[k][i]
            b=rows[k][(i+1)%size]
            if k==0:sheet.face(a,mid,b)
            else:sheet.face(a,b,mid)
    ob=sheet.finish(LABELS[name]+f' · {lod}',root,f'{name}-{lod}',materials)
    me=ob.data
    uv=me.uv_layers.active
    for face in me.polygons:
        k=max(range(3),key=lambda i:abs(face.normal[i]))
        u,v=((1,2),(2,0),(0,1))[k]
        sign=1. if face.normal[k]>0 else -1.
        for i in face.loop_indices:
            p=me.vertices[me.loops[i].vertex_index].co
            uv.data[i].uv=(p[u]*sign+.39*n,p[v]+n*.159)
    me.set_sharp_from_angle(angle=.619)
    me.update()
    if lod==0:
        ob.shape_key_add(name='原层理')
        split=ob.shape_key_add(name='山侧断层错移')
        for j,(x,y,z) in enumerate(sheet.p):
            split.data[j].co.y+=.041*smooth(.052,.189,z)*smooth(-.23,.161,y)
        split.slider_min=-1
        split.value=.307

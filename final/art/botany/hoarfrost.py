"""Lateral twigs. Each collar sits on an actual spur tip in WinterBank.inl."""
from math import sin,cos,pi,tau
from random import Random
from atelier import Sheet,V,Z,orient,unit,gold,resample

KEYS=['rime']
LABELS={'rime':'北山 · 碎枝与宿果'}
EVIDENCE='T04. Hanging fruit and pale winter filaments. Origins are shared with WinterPlane; only their density is constrained by the reference.'
# Engine-space knots, then length to distal bud, heading and slope. No
# camera-facing cards. A broken low fringe, a few lifting sprays on the
# second arm and a trailing fork at the end of the higher of the two.
BUDS=[
 (1.879,4.243,-.298,.716,2.49,-.096),
 (1.951,5.32,-1.57,1.163,2.847,-.16),
 (1.982,5.015,.729,.963,2.421,.182),
 (2.563,5.482,.074,.885,-1.966,.234),
 (2.263,4.631,-.43,1.143,2.867,-.377),
 (2.038,5.011,-.713,1.269,2.246,-.041),
 (3.507,5.29,.659,.973,-2.708,.016),
 (2.767,4.411,.676,.67,2.863,-.069),
 (3.521,5.765,1.217,.781,1.267,.164),
 (3.714,5.929,2.153,.87,-1.835,-.033),
 (4.354,5.217,-.746,.818,2.326,-.247),
 (3.822,5.591,.423,.847,1.749,-.027),
 (3.312,6.239,.556,1.328,2.921,-.081),
 (2.89,7.46,-.5,.981,1.693,.226),
 (4.544,6.849,.683,.417,-1.238,-.108),
 (4.689,7.733,2.339,1.167,2.639,.18),
 (3.113,6.441,-.482,1.119,2.364,-.181),
 (4.119,6.642,.527,1.018,3.046,-.361),
 (5.32,6.631,.419,.948,-2.401,.161),
 (5.712,6.526,1.17,1.348,1.991,-.484),
 (4.838,7.051,1.063,1.015,.816,.028),
 (4.577,6.213,1.824,.637,2.749,-.136),
 (6.222,6.119,.136,.823,-1.161,-.217),
 (6.733,7.134,2.054,1.098,-.916,.156),
 (5.587,5.926,1.09,.791,-2.256,-.258),
 (5.652,5.996,2.216,.681,1.263,-.112),
 (7.18,7.612,1.67,.918,2.836,.361),
 (6.721,6.68,.467,1.114,-.893,-.083)]
WOOD=V((.249,.224,.212))
FELT=V((.876,.911,.978))

def veil(sh,nodes,taper,key):
    # uv.x is physical snow depth; uv.y the arc length. Lower edges
    # disappear into the wood even with partial snow or a shallow wind.
    old=None
    arc=0.
    for j,(p,r) in enumerate(zip(nodes,taper)):
        before=nodes[max(0,j-1)]
        d=unit(nodes[min(len(nodes)-1,j+1)]-before)
        v=unit(d.cross(Z))
        up=v.cross(d)
        arc+=(p-before).length
        rise=(.731+.182*sin(13*arc+6*key)+.076*sin(41*arc-7*key))*max(.21,up.z)
        h=(.0063+.884*r)*rise
        row=[]
        for side in (-1,0,1):
            b=.063*cos(key*21+arc*8)+.86*side
            lift=1.-abs(side)*.943
            q=p+r*(b*v+lift*up)
            normal=unit(.682*side*v+up)
            row.append(sh.v(q,FELT*(.937+.059*lift),(h*lift,arc),key,normal))
        if old:
            for i in (0,1):sh.face(old[i],old[i+1],row[i+1],row[i])
        old=row

def fruit(sh,p,seed,lod):
    rng=Random(seed)
    direct=orient(rng.uniform(-pi,pi))
    c=p+direct*rng.uniform(.012,.041)-Z*rng.uniform(.109,.208)
    sh.strand([p,c],[.0023,.0012],2 if not lod else 1,WOOD)
    radius=rng.uniform(.018,.031)
    n=(7,5,4)[lod]
    count=(5,4,3)[lod]
    old=None
    for j in range(count+1):
        t=j/count
        tilt=(t-.5)*pi*.941
        row=[]
        for k in range(n+1):
            a=tau*(k%n)/n+j*.33
            ray=orient(a)*cos(tilt)+Z*sin(tilt)
            tooth=1.+.093*sin(3*a+2.344*j)
            q=c+ray*(radius*tooth)
            color=V((.358,.194,.106))*(.59+.41*t)
            if t>.845:color=color.lerp(V((.484,.376,.261)),.557)
            row.append(sh.v(q,color,(k/n,t),radius,ray))
        if old:
            for i in range(n):sh.face(old[i],old[i+1],row[i+1],row[i])
        old=row

def create(name,lod,root,materials):
    twig=Sheet(32)
    snow=Sheet(55)
    for i,(x,y,z,width,angle,slope) in enumerate(BUDS):
        seed=Random(18121990+i*19)
        start=V((x,-z,y))
        direction=orient(angle)
        side=Z.cross(direction)
        droop=seed.uniform(.117,.53)
        sway=seed.uniform(-.256,.18)
        knots=[]
        for k in range(7):
            t=k/6.
            h=slope*t-droop*t*t+.036*sin(5.*t)
            jitter=.028*sin(19*t)*sin(pi*t)
            knots.append(start+width*(direction*t+side*(sway*sin(4.*t)+jitter)+Z*h))
        path=resample(knots,2) if lod==0 else knots if lod==1 else [knots[k] for k in (0,2,4,6)]
        radii=[(.0133-.0104*j/(len(path)-1))*(1.,1.074,1.132,1.186,1.462)[lod] for j in range(len(path))]
        twig.strand(path,radii,(5,2,1,1,1)[lod],WOOD)
        if lod<2:veil(snow,path,radii,seed.random())
        for k in range((9,7,4,2,0)[lod]):
            fork=Random(33919+153*k+471*i)
            knot=(6,4,2,4,5,1,3,6,3)[k]
            p=knots[knot]
            toward=unit(knots[knot]-knots[knot-1])
            span=width*fork.uniform(.283,.766)
            turn=(-1 if k%2 else 1)*fork.uniform(.27,1.26)
            axis=unit(toward+side*turn+Z*fork.uniform(-.591,.657))
            q=p+span*axis
            elbow=p.lerp(q,.488)+.071*width*(turn*side+Z*fork.uniform(-1.13,1.41))
            twig.strand([p,elbow,q],[.0069,.00417,.0017],(2,1,1,1,1)[lod],WOOD)
            if lod<1 and k%2==0:veil(snow,[p,elbow,q],[.0069,.00417,.0017],fork.random())
            if k==1 or (k==3 and i%4) or (k==2 and i in [7,19,24]):
                if lod<3:fruit(twig,q,i*1098+391*k,lod)
            for m in range((4,2,0,0,0)[lod]):
                bud=q if m%2 else elbow
                dart=unit(axis+side*fork.uniform(-.96,.87)+Z*fork.uniform(-.679,.493))
                tip=bud+span*fork.uniform(.207,.73)*dart
                joint=bud.lerp(tip,.467)+turn*side*.016*width
                twig.strand([bud,joint,tip],[.0033,.0026,.00086],1,WOOD)
    for sh,label in ((twig,'果序与枝桠'),(snow,'可融积雪')):
        if not sh.faces:continue
        ob=sh.finish(label+f' · {lod}',root,f'{name}-{lod}',materials)
        ob['冬态']='55 → UV.X 积雪深度（米） · UV.Y 弧长'
        ob['局部基准']='WinterBank.inl 低枝 12 处，高枝 16 处。原树根与比例在 Landmarks.inl'

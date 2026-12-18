"""Leifeng | protective plinth. Exterior paving, slot drain and coping only.

One editable 45 degree wedge. The core slab, 2 stair landings, museum
threshold, rails, corner luminaires and remains are kept in Towers.inl.
"""
from __future__ import annotations
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

from leifeng import Field, APOTHEM, SOUTH, LEVELS
from atelier import *
from random import Random

EDGES=(15.57,16.324,16.738,17.758,18.826,19.894,20.971,22.017,
       23.094,24.171,25.248,25.661,26.712,26.947,27.138,27.407)
FIELD=Finish('Strip | 米灰石地',0xB3A596,PAVING,.71,painted=True)
BORDER=Finish('Lip | 挡边',0xBEB7AA,STONE,.77,painted=True)
STRIPE=Finish('Inlay | 青灰带',0x747774,STONE,.71,painted=True)
LOZENGE=Finish('Brass | 嵌铜片',0x90765A,BRONZE,.55)
GROOVE=Finish('Drain | 沟壁',0x373E40,BRONZE,.74)
GRILLE=Finish('Drain | 格栅',0x737976,BRONZE,.62)
FLAG=Finish('Ferrule | 梁钉',0xAAA292,BRONZE,.46)


def plan(r,t,h=0.):
    return SOUTH(r*APOTHEM*t,r,h)


def block(stock,r,q,l,u,z,colour,rng,*,d=.008,h=.007,bottom=-.006):
    """Saw-cut perimeter, closed chamfer, slight run-off towards the drain."""
    span=(r+q)*.5*APOTHEM
    def ring(inset,level):
        a,b=r+inset,q-inset
        x,y=l+inset/span,u-inset/span
        return [plan(radius,t,level-.0013*(radius-.5*(a+b))) for radius,t in ((a,x),(b,x),(b,y),(a,y))]
    idx=len(stock.vertices)
    coat=rng.uniform(.926,1.056)
    body=[ring(0.,bottom)]
    if h>0:body.append(ring(0.,z-h))
    body.append(ring(d,z))
    stock.sweep(body,colour,caps=2)
    for i in range(idx,len(stock.vertices)):
        v=stock.vertices[i]
        wetted=max(0.,1-abs(-v.y-27.04)/.31)*rng.uniform(.128,.248)
        k=coat-wetted
        stock.tints[i]=(k,k+.012,k+rng.uniform(-.019,.018))


def flags(b):
    slabs=b.part('台面 · 石带与径向切缝')
    accents=b.part('台面 · 黄铜嵌片与分水脊')
    rng=Random(1940291)
    for row,(r,q) in enumerate(zip(EDGES,EDGES[1:])):
        if row==13:continue
        band=row in (1,10)
        n=18 if band else 14
        gap=.009/((r+q)*.5*APOTHEM)
        for j in range(n):
            l=2.*j/n-1.+gap
            u=2.*(j+1)/n-1.-gap
            colour=STRIPE if band else BORDER if row==0 or row>=12 or j in (0,n-1) else FIELD
            top=.031+rng.uniform(-.002,.002)
            block(slabs.m,r+.008,q-.008,l,u,top,colour,rng)
            if not band:continue
            c=plan((r+q)*.5,(l+u)*.5,top)
            inset=[X*.246,Y*.105,-X*.246,-Y*.105]
            accents.d.sweep([[c+v*t+Z*h for v in inset] for t,h in ((1.,-.003),(1.,.005),(.927,.009))],
                            LOZENGE,caps=2)
            accents.f.sweep([[c+v*t+Z*h for v in inset] for t,h in ((.647,.007),(.587,.012))],GRILLE,caps=2)
            accents.f.spindle(c,[(.011,.034),(.016,.028),(.018,.018)],FLAG,caps=2,count=6)
    for r in (16.273,16.777,25.188,25.695):
        SOUTH.bar(accents.d,0,r,.033,2*r*APOTHEM,.073,.016,STRIPE,edge=.005)
    for t in (-6./7,1.,6./7):
        # Break at the bronze inlays. Positive-X axis strip shared by two sectors.
        for start,end in ((15.622,16.227),(16.828,25.14),(25.744,26.91)):
            accents.d.beam(plan(start,t,.034),plan(end,t,.034),.14 if t==1 else .076,.016,STRIPE,edge=.004)


def gully(b):
    """A darkened invert behind physical grate bars, continuous around all facets."""
    p=b.part('排水 · 侧沟与雨篦')
    r,q=EDGES[13:15]
    middle=.5*(r+q)
    span=2*middle*APOTHEM
    SOUTH.bar(p.m,0,middle,.006,span,.191,.012,GROOVE)
    for depth in (r+.009,q-.009):
        SOUTH.bar(p.d,0,depth,.018,2*depth*APOTHEM,.024,.027,GRILLE,edge=.003)
    for j in range(14):
        w=span/14
        panel=SOUTH.move((j-6.5)*w,middle)
        for k in range(14):
            x=(k-6.5)*w/14
            panel.bar(p.d,x,0,.022,.047,.163,.024,GRILLE,edge=.003)
        joint=panel.move(w*.5,0)
        if j==13:joint=joint.angle(pi/8)
        joint.bar(p.d,0,0,.024,.062,.177,.023,GRILLE)
        for d in (-.055,.055):
            p.f.spindle(joint(0,d),[(.033,.014),(.038,.011)],FLAG,count=6,caps=2)


def lip(b):
    p=b.part('压顶 · 披水与滴线')
    rng=Random(7053)
    # Top is kept level at the existing open east/west stair landings.
    for i in range(16):
        l,u=i/8-1+.0008,(i+1)/8-1-.0008
        block(p.s,27.416,28.061,l,u,.031,BORDER,rng,d=.014,h=.016,bottom=-.208)
        block(p.m,27.879,28.011,l,u,-.205,STRIPE,rng,d=.007,h=.009,bottom=-.284)
        a,bx=plan(28.019,l,-.213),plan(28.019,u,-.213)
        p.d.beam(a,bx,.048,.054,BORDER,edge=.005)
    SOUTH.bar(p.d,0,27.875,.032,2*27.875*APOTHEM,.048,.014,STRIPE,edge=.003)


def construct():
    b=Field('lf-stone','雷峰塔 · 台面',LEVELS[0],('leifeng-overview','leifeng-walk','leifeng-gallery'))
    b.pivot['apothem_courses_m']=EDGES
    b.pivot['landing_at_m']=49.85
    b.pivot['scope']='仅外平台。遗址展示、楼梯连接、基础承台与栏杆保持运行程序的原标高和范围。'
    flags(b)
    gully(b)
    lip(b)
    b.save('LeifengTerrace.blend',(-9.18,-23.023,2.618),(-9.194,-26.972,.036),49.)


if __name__=='__main__':
    construct()

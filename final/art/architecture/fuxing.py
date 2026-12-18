"""Fuxing Temple. Split-level courtyard retaining the extant building axes and DEM."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True

from math import ceil
from random import Random
from atelier import *
from gablework import gable

REF=Datum(metric(120.140120525,30.216755075),(.82348163,-.56734294),231.38)
WALL=Finish('Vermilion | 墙面灰浆',0xA64431,LIME,.82)
BEAM=Finish('Oxide | 红木檩',0x753732,LACQUER,.54)
WARM=tuple(Finish(f'Step {i+1} | 花岗踏面',v,STONE,.74)
           for i,v in enumerate((0xADA79A,0xB2AA9A,0xABA699,0xAAA592,0xACA897,0xB1AA9D)))
SLATES=tuple(Finish(f'Court {j+1} | 青灰地铺',v,STONE,.79)
             for j,v in enumerate((0x8A928C,0x8B9084,0x888C82,0x898F89,0x93948B)))
LIGHT=Finish('Light sill | 挡水石',0xBBB5A5,STONE,.71)
PALE=Finish('Plinth | 勒脚',0xB5AB96,STONE,.72)
MOSS=Finish('Gully | 沟边湿痕',0x777D70,STONE,.85)
SOIL=Finish('Soil | 树穴覆土',0x534434,STONE,.94)
CHANNEL=Finish('Drain recess | 砌石槽底',0x565750,STONE,.8)
SLAT=Finish('Iron | 窨井篦',0x53564C,BRONZE,.71)
BEDS=[(-3.665,-1.223,.731),(-2.461,13.24,.593),(18.97,9.42,.706),
      (18.68,.051,.659),(-21.64,11.217,.708),(20.346,-12.166,.615)]


def slab(stock,x1,x2,y1,y2,z,finish,rng,*,thickness=.047,gap=.009,edge=.003):
    if min(x2-x1,y2-y1)<gap+.022:return
    top=z+.013+rng.uniform(-.0015,.0015)
    stock.block(((x1+x2)*.5,-(y1+y2)*.5,top-.5*thickness),
                (x2-x1-gap,y2-y1-gap,thickness),finish,tex=(rng.uniform(0,6),rng.uniform(0,6)),edge=edge)


def clipping(box):
    # Leave real sockets in the paving at the existing tree centres.
    for x,z,r in BEDS:
        x1,x2,z1,z2=box
        if x1>=x+r or x2<=x-r or z1>=z+r or z2<=z-r:continue
        for entry in ((x1,min(x-r,x2),z1,z2),(max(x+r,x1),x2,z1,z2),
                      (max(x-r,x1),min(x+r,x2),z1,min(z-r,z2)),
                      (max(x-r,x1),min(x+r,x2),max(z+r,z1),z2)):
            if entry[1]-entry[0]>.026 and entry[3]-entry[2]>.026:
                yield entry
        return
    yield box


def pave(asset,tag,plan,height,palette,rng,*,across=True,pitch=.702,course=1.23,stagger=True,simple=False):
    x,z,X,Z=plan
    body=asset.part(tag)
    n=max(1,round((Z-z if across else X-x)/pitch))
    for i in range(n):
        e,f,lo,hi=(x,X,z,Z) if across else (z,Z,x,X)
        width=(hi-lo)/n
        j=0
        while f-e>.035:
            run=course*rng.uniform(.925,1.075) if stagger else course
            if not j and i%2 and stagger:run*=.515
            limit=f if f-e<run+.317 else min(f,e+run)
            b=lo+width*i
            box=(e,limit,b,b+width) if across else (b,b+width,e,limit)
            for q in clipping(box):
                slab(body.m if simple else body.d,*q,height,rng.choice(palette),rng,edge=0 if simple else .003)
            e=limit
            j+=1


def drain(asset,key,x,z,width,length,height,rng):
    p=asset.part(key)
    vertical=length>width
    row=Bay(V((x,-z,height)),Y if vertical else X)
    size=max(length,width)
    channel=min(length,width)
    n=max(1,round(size/1.21))
    step=size/n
    row.bar(p.m,0,0,.003,size,channel,.016,CHANNEL)
    for j in range(n):
        dx=step*(j+.5)-size*.5
        for s in (-1.,1.):
            row.bar(p.d,dx,s*(.5*channel-.044),.014,step-.008,.079,.028,rng.choice((MOSS,SLATES[0])),edge=.004)
        panel=step-.011
        if j%4!=1:
            row.bar(p.d,dx,0,.015,panel,channel-.201,.027,rng.choice(SLATES),edge=.005)
        else:
            for s in (-1,1):row.bar(p.d,dx,s*(.5*channel-.106),.012,panel,.029,.022,SLAT)
            m=round(panel/.061)
            for i in range(m):
                row.bar(p.f,dx+panel*((i+.5)/m-.5),0,.018,.031,channel-.183,.018,SLAT,edge=.003,direction=1)


def apron(asset):
    rng=Random(115511)
    # Existing local levels of terrace(), upperCourt() and the south approach.
    gate=21.414
    centre=6.45
    base=0.
    south=-.73
    west=-.92
    k=asset.part('铺装 · 轴线踏道与压边')
    # Three columns of longer dressed stones, arranged across the central flight.
    left,right=centre-1.489,centre+1.489
    z0,z1=-4.014,25.616
    for j in range(27):
        front=z0+j*(z1-z0)/27
        back=z0+(j+1)*(z1-z0)/27
        for a,b in ((left,left+.576),(left+.576,right-.576),(right-.576,right)):
            slab(k.m,a,b,front,back,base,rng.choice(WARM),rng,thickness=.059,gap=.013,edge=.005)
        for sign in (-1.,1.):
            cx=centre+sign*1.579
            slab(k.m,cx-.09,cx+.09,front,back,base,SLATES[2],rng)
    for sign in (-1.,1.):
        drain(asset,'铺装 · 中沟',centre+1.857*sign,(z0+z1)*.5,.376,z1-z0,base,rng)
    # Drainage channels coincide with the horizontal projections of the old eaves.
    x0,x1=centre-2.045,centre+2.045
    pave(asset,'内院 · 西段',(-4.726,-4.014,x0,16.461),base,PAVERS,rng)
    pave(asset,'内院 · 东段',(x1,-4.014,19.753,16.461),base,PAVERS,rng)
    for x,width in ((-.194,9.194),(14.145,11.3)):
        drain(asset,'门内 · 檐下落水',x,16.669,width,.411,base,rng)
    pave(asset,'门内侧廊 · 西段',(-4.805,16.882,x0,18.21),base,WARM,rng,across=False)
    pave(asset,'门内侧廊 · 东段',(x1,16.882,19.795,18.21),base,WARM,rng,across=False)
    # North apron beneath the main hall. Preserve the original 6.04 m flight.
    pave(asset,'正殿前 · 西跨',(-4.75,-6.75,3.219,-4.014),base,WARM,rng,across=False)
    pave(asset,'正殿前 · 东跨',(9.681,-6.75,19.753,-4.014),base,WARM,rng,across=False)
    for cx in (-.753,13.432):
        drain(asset,'正殿 · 檐沟',cx,-6.131,7.927,.384,base+.018,rng)
    pave(asset,'正殿前 · 檐廊',(-5.46,-9.485,18.36,-6.768),1.31,WARM,rng)
    # Central west stair and return into the lower service court.
    pave(asset,'西夹道 · 直铺',(-12.408,2.776,-4.729,7.927),base,SLATES,rng,across=False,pitch=.633)
    pave(asset,'下院 · 横铺',(-25.499,2.25,-14.836,18.715),west,PAVERS,rng,across=False,pitch=.733,simple=True)
    pave(asset,'下院 · 门前',(-25.499,18.716,-13.11,23.94),west,SLATES,rng,pitch=.843,simple=True)
    # Long threshold, door steps and approach on the south edge.
    pave(asset,'山门前 · 西',(-10.28,25.645,3.974,31.63),south,PAVERS,rng,simple=True)
    pave(asset,'山门前 · 东',(8.93,25.645,32.775,31.63),south,PAVERS,rng,simple=True)
    pave(asset,'山门前 · 正',(3.974,27.326,8.93,31.63),south,WARM,rng,pitch=.711)
    # Change orientation in the east gallery to carry rain along the long joint.
    pave(asset,'东廊 · 顺铺',(19.753,-4.566,23.788,23.94),base,SLATES,rng,across=False,pitch=.589)
    drain(asset,'东廊 · 纵沟',23.973,9.687,.366,28.508,base,rng)
    pave(asset,'东廊 · 阶前',(24.158,-4.566,25.141,23.94),base,WARM,rng,across=False,pitch=.98)
    # Stone sockets around the already anchored trees.
    wells=asset.part('六处原树穴 · 压边')
    for i,(x,z,r) in enumerate(BEDS):
        level=west if x<-15 else base
        p=V((x,-z,level))
        asset.mark('原树位 '+str(i+1),p)
        wells.m.block(p+Z*.006,(2*r,2*r,.027),SOIL)
        for j,(name,u) in enumerate(FACADES):
            edge=Bay(p,u)
            edge.bar(wells.m,0,r-.067,.045,2*r-(.14 if not j%2 else .136),.125,.116,SLATES[(i+j)%5],edge=.011)
            edge.bar(wells.d,0,r-.129,.068,2*r-.224,.024,.043,MOSS,edge=.004)
    # Long single stones along the building plinth and the west flat roof.
    pave(asset,'西配房 · 屋顶铺地',(-31.325,-14.498,-18.895,-5.102),west+6.056,SLATES,rng,pitch=.9,simple=True)
    p=asset.part('西配房 · 滴边')
    for sign in (-1.,1.):
        p.m.block((-25.11,9.804+4.996*sign,west+6.036),(12.988,.169,.142),PALE,edge=.014)
        p.m.block((-25.11+6.363*sign,9.804,west+6.036),(.191,9.793,.142),PALE,edge=.014)
    for x,z,w,run,rise,y in ((6.45,-4.014,6.04,2.74,1.31,0),(6.45,27.324,4.52,1.699,.73,south)):
        steps=round(rise/.153+.499)
        r=rise/steps
        step=run/steps
        p=asset.part('踏面 · 正殿' if y==0 else '踏面 · 山门')
        for j in range(steps):
            row=Bay(V((x,-z+step*j,y+r*(j+1))),X)
            for i in range(5):
                offset=w*((i+.5)/5-.5)
                row.bar(p.m,offset,-step*.5,.001,w*.2-.013,step-.006,.031,rng.choice(WARM),edge=.004)
                row.bar(p.d,offset,.007,-.007,w*.2-.015,.039,.052,LIGHT,edge=.006)
                row.bar(p.d,offset,.005,-.079,w*.2-.012,.024,r-.042,rng.choice(PAVERS))
                for v in (-.046,-.073):
                    row.bar(p.f,offset,v,.016,w*.2-.068,.005,.004,SLATES[1])
    # Course ends in the plinth return. Do not bridge the centre stair.
    for x in (-1.094,14.03):
        for i in range(7):
            px=x+(i-3)*1.231
            k.m.block((px,6.704,1.214),(1.222,.186,.195),rng.choice(WARM),edge=.011)
            k.d.block((px,6.64,1.114),(1.211,.071,.034),SLATES[4],edge=.005)


def make():
    b=Building('fuxing','福星观 · 山门与院心',REF,shots=('peak-front','peak-gate','peak-hall','peak-walk','peak-Fsun'))
    apron(b)
    from guardians import pair
    pair(b)
    center=V((6.45,-21.414,4.684))
    gable(b,'山门',center,(10.81,4.7385),2.846,.72,.536,pitch=.249,wall=WALL,finish=BEAM,sweep=.337)
    p=b.part('山门 · 月梁与脊托')
    p.s.block(center-Z*.136,(17.42,6.747,.157),BEAM)
    for k in (-1,1):
        row=Bay(center,X*k)
        row.bar(p.m,0,3.448,-.178,17.658,.151,.211,BEAM,edge=.014)
        for j in range(-8,9):
            x=j*1.047
            row.bar(p.d,x,3.618,-.237,.122,.625,.137,BEAM,direction=1,edge=.009)
            row.bar(p.d,x,3.806,-.254,.137,.417,.092,CINNABAR,direction=1,edge=.007)
        for j in (-1.,1.):
            row.bar(p.d,j*1.762,3.664,-.407,.191,.356,.162,BEAM,edge=.018)
    b.mark('原福星观匾额轴心',(6.45,-25.143,3.837))
    b.save('FuxingCourts.blend',(17.,-53.,33.),(5.84,-5.11,0),38.)


if __name__=='__main__': make()

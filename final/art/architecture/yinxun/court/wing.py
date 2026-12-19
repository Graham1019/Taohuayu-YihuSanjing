"""Fit nine tube and nine pan courses from the central east bay into either hip."""
import bpy
from random import Random
from math import pi,sin,cos
from dataclasses import replace
from fitting import cut,pieces,X,Y,Z,V,dist
from arris import corners
from east_tiles import ROOF,PITCH,CLAY,CROWN,BOTTOM,pos,mould,shield

class Recorded(Random):
    """Supply the old seal's radius and offsets to the east mould."""
    def __init__(self,i,gauge,c):
        super().__init__(7919+1741*i)
        vec=c-ROOF.at(i*PITCH,0.)
        self.record=iter((gauge,vec.x,vec.z))
    def uniform(self,a,b):
        sample=super().uniform(a,b)
        return next(self.record,sample)

class Eave:
    def __init__(self,stock,north):
        self.stock=stock
        self.prefix='东北翼 · ' if north else '东南翼 · '
    def add(self,name,k):return self.stock.part(self.prefix+name,k)

def tagged(seq,part):
    return tuple(replace(v,name=v.name.replace(' · 507 ',f' · {part} '),part=float(part)) for v in seq)

def run(work,i,width,rng):
    cover=bool(width)
    y=(i if cover else i+.5)*PITCH
    low=rng.uniform(-.072,-.066) if cover else -.057
    if not cover:width=.061
    end=lambda q:ROOF.run*min(.85,ROOF.clip(abs(q)))
    high=end(y)
    steps=max(1,round((high-low)/(.125 if cover else .207)))
    stock=work.add('下檐 · '+('筒瓦' if cover else '板瓦'),'D')
    # Carry the same part, spacing and along-slope texture scale around
    # the visible corner. The diagonal termination is buried in the hip.
    palette=tagged(CROWN,518) if cover else tagged(BOTTOM,519)
    primary=rng.choice(palette)
    stations=[(low,0.)]
    mats=[]
    for j in range(1,steps):
        s=low+(high-low)*j/steps+rng.uniform(-.015,.015)
        h=rng.uniform(.009,.013) if cover else rng.uniform(.006,.009)
        colour=primary if rng.random()<.54 else rng.choice(palette)
        stations.extend(((s-.003,rng.uniform(-.0009,.0011)),(s+.001,.78*h),(s+.006,h)))
        mats.extend((colour,palette[0],colour))
    stations.append((high,0.))
    mats.append(primary)
    n=(20 if abs(i)<=16 else 16) if cover else 4
    v0=rng.uniform(-1.63,1.27)
    rows=[]
    for u,bump in stations:
        line=[]
        for k in range(n+1):
            if cover:
                a=pi*k/n
                off=-(width+bump)*cos(a)
                lift=.995*(width+bump)*sin(a)-.0035
            else:
                t=k/2.-1.
                off=t*width
                lift=.014+.017*t*t+bump
            # Slide only the last course terminus sideways and into the
            # ridge bed. The previous lap and its arris stay square.
            x=u
            if u==high:x=end(y+off)+.006
            line.append(pos(y+off,x,lift))
        rows.append(line)
    uv=[]
    lengths=[list(dist(line)) for line in zip(*rows)]
    for j,row in enumerate(rows):
        across=[(k-n*.5)*pi*(width+.005)/n for k in range(n+1)] if cover else list(dist(row))
        # On the north pan, U already records the oblique hip cut.
        # Measure V across the last full transverse section so that the
        # diagonal cannot count twice. Retain the south master exactly.
        if not cover and i>0 and j==len(rows)-1:across=list(dist(rows[j-1]))
        uv.append([(lengths[k][j],v+v0) for k,v in enumerate(across)])
    first=len(stock.vertices)
    stock.patch(rows,primary,uv=uv,soft=True,faces=mats)
    for j,row in enumerate(rows):
        for k,p in enumerate(row):
            q=(p.y-y)/width
            flow=(1.-abs(q))**2*(.02 if cover else .125)
            road=max(.0,1.-(stations[j][0]+.057)/.119)
            pigment=.996+.022*q-.042*road-flow
            stock.tints[first+j*(n+1)+k]=(pigment,pigment+.011*flow,pigment+.03*flow)

def wing(stock,north=False):
    host=Eave(stock,north)
    sign=1 if north else -1
    base='下檐 · 东瓦 · '
    axis=(X+.032*Z).normalized()
    centres={}
    for layer,count in (('M',9),('D',18),('F',66 if north else 65)):
        ob=bpy.data.objects[base+layer]
        def selected(p):
            return (ob.data.materials[p.faces[0].material_index]['wl_kind']==7
                    and 13.46<sign*p.c.y/PITCH<22.52)
        if layer=='M':
            for p in pieces(ob):
                if not selected(p):continue
                ring=[ob.matrix_world@v.co for v in p.points[14:28]]
                pivot=sum(ring,V())/14
                centres[round(p.c.y/PITCH)]=((ring[0]-pivot).length,pivot-axis*.014)
        cut(ob,selected,count)
    if sorted(centres)!=sorted(sign*k for k in range(14,23)):raise ValueError('Changed wing')
    for i,(gauge,centre) in sorted(centres.items()):
        rng=Recorded(i,gauge,centre)
        mould(host,i,rng)
        run(host,i,gauge,rng)
    for i in (range(13,22) if north else range(-22,-13)):
        rng=Random(2337+i*643)
        run(host,i,None,rng)
        edge=host.add("下檐 · 滴水下沿","F")
        start=len(edge.vertices)
        shield(host,(i+.5)*PITCH,rng)
        corners(edge,start)

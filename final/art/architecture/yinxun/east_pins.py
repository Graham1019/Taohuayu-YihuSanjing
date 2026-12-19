"""Turn the four near rivet heads and both near sockets on their saved axes."""
from math import tau,sin,cos
import bpy
from woodshop import Stock,Z
from fitting import pieces,arris_uv
from east_wood import LOCK
from east_wire import renew


def measure(ob,p,before):
    # Each old profile is a ring with a horizontal first radius. Opposite
    # points locate the axis without assuming any leaf angle or translation.
    points=[ob.matrix_world@v.co for v in p.points]
    rows=[]
    for i in range(0,len(points),before):
        center=(points[i]+points[i+before//2])*.5
        right=points[i]-center
        def at(t):
            return center+right*cos(t)+Z*(right.length*sin(t))
        if any((at(tau*j/before)-q).length>.000002
               for j,q in enumerate(points[i:i+before])):
            raise ValueError('This fitting has been changed. Check its axis.')
        rows.append([at(tau*j/18) for j in range(18)])
    stock=Stock()
    stock.sweep(rows,LOCK,soft=True,caps=2 if before==12 else 0)
    if before==12:
        # The original head was smoothed through its small closing face.
        # A hard normal break here leaves a flat disc inside the reflection.
        stock.smooth[-1]=1
    arris_uv(stock,0,18,(0.,0.))
    return stock


def apply(work):
    for name,old,rows,total in (('格扇 · 附件',12,4,4),('通间 · 折门直执手',16,8,2)):
        ob=bpy.data.objects['东次间 · '+name+' · F']
        previous=[]
        rates=[]
        for p in pieces(ob):
            if p.c.y>0 or len(p.points)!=rows*old:
                continue
            f=p.faces[0]
            if ob.data.materials[f.material_index].name!=LOCK.name:
                raise ValueError('Unexpected brass finish')
            previous.extend(v.index for v in p.points)
            uv=ob.data.uv_layers.active.data[f.loop_start].uv.copy()
            rates.append((measure(ob,p,old),f.material_index,uv))
        if len(rates)!=total:
            raise ValueError('Unexpected number of '+name)
        renew(ob,previous,rates)

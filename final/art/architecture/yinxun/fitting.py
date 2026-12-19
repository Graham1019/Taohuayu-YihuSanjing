"""Small reversible operations on the saved east bay. All dimensions are metres."""
from collections import defaultdict
from random import Random
import bpy
import bmesh
from woodshop import (V,X,Y,Z,Stock,Bay,Finish,WOOD,LACQUER,TILE,STONE,BRONZE,
                      profile,dist)
from stamp import pieces


def new_finish(part, name, tint, kind, roughness):
    return Finish(f"东 · {part} {name}", tint, kind, roughness, float(part), True)


def piece_finish(p):
    return f"{p.c.x:.4f},{p.c.y:.4f},{p.c.z:.4f}"


def cut(obj, predicate, expected=None):
    """Delete whole connected members only, leaving edited neighbours intact."""
    selected = [p for p in pieces(obj) if predicate(p)]
    if expected is not None and len(selected) != expected:
        raise RuntimeError(f"Check edit in {obj.name} ({len(selected)} selections, expected {expected})")
    if not selected:
        return
    rows = [v.index for p in selected for v in p.points]
    if len(rows)==len(obj.data.vertices):
        bpy.data.objects.remove(obj,do_unlink=True)
        return
    mesh = bmesh.new()
    mesh.from_mesh(obj.data)
    mesh.verts.ensure_lookup_table()
    bmesh.ops.delete(mesh,geom=[mesh.verts[i] for i in rows],context='VERTS')
    mesh.to_mesh(obj.data)
    mesh.free()
    obj.data.update()


def shifted(p,seed):
    return Random(seed+' @ '+piece_finish(p))


def tint_range(stock,first,tint):
    for j in range(first,len(stock.vertices)):
        q = tint(stock.vertices[j])
        if isinstance(q,(float,int)):
            q=(q,q,q)
        stock.tints[j]=q


def band_uv(stock,first,count,origin):
    """Use a single measured V perimeter on a family of similar sections.

    Stock.sweep uses the most recent row's edge lengths for a whole strip.
    At a change in diameter, that cuts the UVs all the way around a post.
    Use the mean section for the circumferential chart. Allow a point to
    slide along the tangent of its own corner on an inset square plinth.
    """
    vertices=stock.vertices[first:]
    nr=len(vertices)//count
    if nr*count!=len(vertices) or count<=4:
        raise ValueError("Unexpected sweep")
    section=[sum(vertices[j::count],V())/nr for j in range(count)]
    tangent=[(section[(j+1)%count]-section[j-1]).normalized() for j in range(count)]
    distance=list(dist(section+section[:1]))
    v=[(p-section[i%count]).dot(tangent[i%count]) for i,p in enumerate(vertices)]
    offset=len(stock.uv)
    for poly in reversed(stock.polygons):
        if poly[0]<first:break
        offset-=2*len(poly)
        if len(poly)!=4:continue
        j=(poly[0]-first)%count
        for k,u in enumerate(poly):
            station=j+int(k in (1,2))
            stock.uv[offset+2*k+1]=origin+distance[station]+v[u-first]


def arris_uv(stock,first,count,origin):
    """Unroll each longitudinal facet separately at a pinched bevel.

    Corresponding cross edges are parallel. Measure each step normal to
    those edges so even a narrow face can turn through an oblique shoulder
    without folding the chart. UV seams stay on the cut arrises.
    """
    points=stock.vertices[first:]
    rows=[points[i:i+count] for i in range(0,len(points),count)]
    coords={}
    v=origin[1]
    for j in range(count):
        k=(j+1)%count
        anchor=rows[0][j]
        edge=rows[0][k]-anchor
        across=edge.normalized()
        u=origin[0]
        for i,row in enumerate(rows):
            if i:
                delta=row[j]-rows[i-1][j]
                u+=(delta-across*delta.dot(across)).length
            for index in (j,k):
                coords[j,first+i*count+index]=(u,v+(row[index]-anchor).dot(across))
        v+=edge.length
    offset=len(stock.uv)
    for poly in reversed(stock.polygons):
        if poly[0]<first:break
        offset-=2*len(poly)
        if len(poly)!=4:continue
        j=(poly[0]-first)%count
        for k,index in enumerate(poly):
            pair=coords[j,index]
            stock.uv[offset+2*k]=pair[0]
            stock.uv[offset+2*k+1]=pair[1]


class EastBay:
    """Use the same layer keys and pivot the C++ site already knows."""
    def __init__(self):
        self.pivot=bpy.data.objects["曲院双檐阁"]
        self.group={key:bpy.data.objects[f"下层 · 西柱枋 · {key}"].users_collection[0] for key in "SMDF"}
        self.stock=defaultdict(Stock)

    def add(self, name, k):
        return self.stock[name,k]

    def finish(self):
        for (name,k),s in self.stock.items():
            if not s.polygons:
                raise RuntimeError(f"Empty stock {name}")
            low,high=zip(*((min(t),max(t)) for t in zip(*s.vertices)))
            center=(V(low)+V(high))*.5
            # Keep the colour multiplier visible in Principled previews too.
            if not s.tints:
                s.tints[0]=(1.,1.,1.)
            obj=s.build(f"东次间 · {name} · {k}","qy-"+k.lower(),self.group[k],base=center)
            obj.parent=self.pivot
            obj["anchor"]="Pavilion, east approach. Coordinates relative to the 2.005 m floor."
        bpy.context.view_layer.update()
        self.stock.clear()


def bead(stock,center,width,height,stile,depth,mat,mitre=True,edge=.002):
    """Fitted frame, four grain directions, a small lap into each mitre."""
    x,y,z=center
    def mitred(rows, direction, origin):
        # A rectangular UV strip over an oblique mitre kinks the apparent
        # wood fibres. Project the measured length after each cut instead.
        previous=0.
        left,right=map(stock.ring,rows)
        for i in range(len(rows[0])):
            j=(i+1)%len(rows[0])
            edge=rows[0][j]-rows[0][i]
            size=(edge-direction*edge.dot(direction)).length
            q=(rows[0][i],rows[0][j],rows[1][j],rows[1][i])
            uv=[(origin[0]+p.dot(direction), origin[1]+previous+off)
                for p,off in zip(q,(0.,size,size,0.))]
            stock.face((left[i],left[j],right[j],right[i]),uv,mat)
            previous+=size
    for k in (-1,1):
        ext=width*.5
        off=height*.5-stile*.5
        ring=profile(stile,depth,edge)
        # Along Y, Z and X are the two positive section axes.
        rows=[[V((x+b,y+i*(ext-(.5*stile-a*k if mitre else stile)),z+k*off+a))
               for a,b in ring] for i in (-1.,1.)]
        mitred(rows,Y,(2.*z+x*.97+k*.472,1.54*y))
        ext=height*.5
        off=width*.5-stile*.5
        rows=[[V((x+a,y+k*off+b,z+i*(ext-(.5*stile-b*k if mitre else 0.))))
               for a,b in profile(depth,stile,edge)] for i in (-1.,1.)]
        mitred(rows,Z,(x+z+k*.74,y+z*.192))

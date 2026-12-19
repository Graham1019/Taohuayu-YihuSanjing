"""Refit just the near pair of drop pulls at the same eye and UV origins."""
import bpy
import bmesh
from math import atan2,cos,sin,tau
from woodshop import Stock
from fitting import X,Y,Z,V,pieces
from east_wood import LOCK,RUBBED,oval


def stock(pivot,eye,spans):
    wire=Stock()
    if eye:
        oval(wire,pivot,X,Z,.0089,.0089,.0027,spans,LOCK)
    else:
        up=V((.107,0.,1.)).normalized()
        crown=pivot-Z*(.0089-.0027-.0035)
        oval(wire,crown-up*.028,Y,up,.0168,.028,.0035,spans,RUBBED,sides=12)
        if spans>36:
            # A line at offset d from a plane curve picks up d times
            # the change in its normal angle in extra arc length. Share
            # two thirds of the nonuniform part with the inside strands.
            # This leaves a single UV seam where the pull enters the eye.
            length=wire.uv[-2]
            for i in range(spans):
                for k,step in enumerate((0,0,1,1)):
                    theta=tau*(i+step)/spans
                    normal=atan2(.028*sin(theta),.0168*cos(theta))%tau
                    if i+step in (0,spans):
                        continue
                    for j in range(12):
                        idx=8*(12*i+j)+2*k
                        u,v=wire.uv[idx:idx+2]
                        wire.uv[idx]+=(2./3.)*.0035*cos(v/.0035)*(normal-tau*u/length)
    return wire


def apply(work):
    ob=bpy.data.objects['东次间 · 格扇 · 穿环 · D']
    mesh=ob.data
    previous=[]
    rates=[]
    uv=mesh.uv_layers.active
    for p in pieces(ob):
        if p.c.y>0:
            continue
        f=p.faces[0]
        eye=mesh.materials[f.material_index].name==LOCK.name
        # The sharpest view is "pull" at 1080p. Test every meridian of
        # each tube, retaining the old 10- and 12-sided cross sections.
        before,after=(20,28) if eye else (36,48)
        pivot=V((2.921,p.c.y,1.238))
        old=stock(pivot,eye,before)
        if len(old.vertices)!=len(p.points) or any(
                (ob.matrix_world@v.co-q).length>.000002 for q,v in zip(old.vertices,p.points)):
            raise ValueError('A pull has been refitted. Adjust it in the master.')
        previous.extend(v.index for v in p.points)
        rates.append((stock(pivot,eye,after),f.material_index,uv.data[f.loop_start].uv.copy()))
    if len(rates)!=4:
        raise ValueError('Expected a pair of eye and drop fittings')
    renew(ob,previous,rates)


def renew(ob,previous,rates):
    # Keep the opposite pair in the same object with their old UV islands.
    mesh=ob.data
    uv=mesh.uv_layers.active
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm,geom=[bm.verts[k] for k in previous],context='VERTS')
    chart=bm.loops.layers.uv[uv.name]
    paint=bm.verts.layers.float_color['wl_color']
    local=ob.matrix_world.inverted()
    for wire,slot,offset in rates:
        vertices=[bm.verts.new(local@q) for q in wire.vertices]
        for v in vertices:
            v[paint]=(1.,1.,1.,1.)
        j=0
        for i,indices in enumerate(wire.polygons):
            face=bm.faces.new([vertices[v] for v in indices])
            face.material_index=slot
            face.smooth=bool(wire.smooth[i])
            for loop in face.loops:
                loop[chart].uv=(offset.x+wire.uv[j],offset.y+wire.uv[j+1])
                j+=2
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    bpy.context.view_layer.update()

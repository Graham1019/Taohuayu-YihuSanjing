"""Refresh only the XZ projections at the 36 buried ends of the stair cuts."""
import bpy


def project(ob,count,width):
    mesh=ob.data
    cuts=[f for f in mesh.polygons if f.loop_total>4]
    if len(cuts)!=count or any(f.loop_total!=width or abs(f.normal.y)<.99999 for f in cuts):
        raise ValueError('Check cut faces in '+ob.name)
    uv=mesh.uv_layers.active.data
    for face in cuts:
        for k in face.loop_indices:
            point=ob.matrix_world@mesh.vertices[mesh.loops[k].vertex_index].co
            # Keep the same projected phase. Moving an arris must not make
            # a skinny triangle inherit the UV of its previous outline.
            uv[k].uv=(point.x,point.z)
    mesh.update()


def apply(work):
    for i in range(1,7):
        project(bpy.data.objects[f'东次间 · 登级 · 第{i}步 · M'],4,27)
    project(bpy.data.objects['东次间 · 登级 · 细缝填灰 · M'],12,32)

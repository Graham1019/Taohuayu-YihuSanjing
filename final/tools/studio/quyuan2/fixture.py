"""Blender diagnostic fixture. Export through the project's normal WLX path.

Four boards show (+U,+V), (-U,+V), (+U,-V), reflected object transform.
The lower row uses 4 geometrically identical globes, differing only in finish.
No Blender lighting or preview-only material node is assumed to be exported.
"""
import sys
from pathlib import Path
import math
import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import export

def build(dest):
    dest.mkdir(parents=True, exist_ok=True)
    if (dest/'Axes.blend').exists():
        raise FileExistsError('Use a fresh work directory')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    sc.name = 'Quyuan • UV and highlights'
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 12
    sc.cycles.max_bounces = 2
    sc.cycles.use_denoising = False
    sc.render.resolution_x, sc.render.resolution_y = 1920, 1080
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'Standard'
    sc.world = bpy.data.worlds.new('Sky')
    sc.world.use_nodes = True
    sc.world.node_tree.nodes['Background'].inputs[1].default_value = .65
    light = bpy.data.lights.new('Day', 'SUN')
    light.energy = .91*math.pi
    light.angle = math.radians(2)
    lamp = bpy.data.objects.new('Day', light)
    lamp.rotation_euler = Vector((.19934754, .7826541, -.589672)).to_track_quat('-Z', 'Y').to_euler()
    sc.collection.objects.link(lamp)
    cam = bpy.data.cameras.new('3m • 2.50 × 1.40625')
    cam.lens = 36*3/2.5
    cam.sensor_fit = 'HORIZONTAL'
    ob = bpy.data.objects.new('Camera', cam)
    sc.collection.objects.link(ob)
    ob.location = (0, -3, 0)
    ob.rotation_euler = (math.pi/2, 0, 0)
    sc.camera = ob
    boards = []
    for i, x in enumerate([-.9, -.3, .3, .9]):
        shape = [(.52, 1., .52), (.80, .4, .42), (.36, 2., .65), (-.63, 1.2, .28)][i]
        m = bpy.data.meshes.new(['U V','-U V', 'U -V', 'det < 0'][i])
        corners = [(-.26,-.26), (.26,-.26), (.26,.26), (-.26,.26)]
        m.from_pydata([(a/abs(shape[0]),0,b/shape[2]) for a,b in corners], [], [(0,1,2),(2,3,0)])
        layer = m.uv_layers.new(name='Metres')
        for j, loop in enumerate(m.loops):
            a, b = corners[loop.vertex_index]
            layer.data[j].uv = ((-a if i==1 else a)+.26,(-b if i==2 else b)+.26)
        p = bpy.data.objects.new(m.name, m)
        p.scale = shape
        p.location = (x,0,.32)
        sc.collection.objects.link(p)
        boards.append(p)
        bpy.ops.mesh.primitive_uv_sphere_add(segments=96,ring_count=48,radius=.245,location=(x,0,-.31))
        globe = bpy.context.object
        globe.name = 'Rough' if i%2 else 'Gloss'
        for f in globe.data.polygons:
            f.use_smooth = True
        for item, kind, r in [(p,5,.42), (globe,4 if i%2 else 6,.91 if i%2 else .12)]:
            mat = bpy.data.materials.new(item.name)
            mat.use_nodes = True
            bsdf = mat.node_tree.nodes.get('Principled BSDF')
            mat['wl_kind'], mat['wl_part'] = kind, -1.
            mat['wl_srgb'] = [.48,.32,.20]
            mat.roughness = r
            bsdf.inputs['Roughness'].default_value = r
            bsdf.inputs['Base Color'].default_value = [v**2.2 for v in mat['wl_srgb']]+[1.]
            item.data.materials.append(mat)
            item['wl_asset']='verify/tiles'
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Axes.blend'), compress=True)
    export.main(dest/'loops')
    fov = 2*math.degrees(math.atan(1.40625/6.))
    text = ''
    for tag, x in [('left',-.93),('centre',0.),('right',.93)]:
        text += f'{tag} @ 2 0 0 0 6.37 {x} 64 3 0 64 0 {fov:.9f} empty\n'
    (dest/'axes.txt').write_text(text,encoding='utf-8')
    sc.render.filepath = str(dest/'Cycles.png')
    bpy.ops.render.render(write_still=True)

if __name__ == '__main__':
    build(Path(sys.argv[sys.argv.index('--')+1]).resolve())

"""Two neutral material and shape checks in Blender. The runtime is evaluated separately."""
from pathlib import Path
from mathutils import Vector
import bpy,sys
out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
out.mkdir(exist_ok=True,parents=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=8
s.cycles.use_denoising=True
s.world=bpy.data.worlds.new('Overcast')
s.world.use_nodes=True
bg=s.world.node_tree.nodes.get('Background')
bg.inputs[0].default_value=(.84,.873,1.,1)
bg.inputs[1].default_value=.64
lamp=bpy.data.lights.new('Skylight','SUN')
lamp.energy=3.9
lamp.angle=.11
key=bpy.data.objects.new('Rake',lamp)
key.rotation_euler=(.38,-.88,-.53)
s.collection.objects.link(key)
lens=bpy.data.cameras.new('Test')
lens.type='ORTHO'
cam=bpy.data.objects.new('Bed',lens)
s.camera=cam
s.collection.objects.link(cam)
views=[('whole',(0,0,.67),(-.499,.505,3.),3.37),
       ('litter',(-.532,.553,.914),(-1.852,.79,2.312),1.217)]
if '沿径' in s.name:
    views=[('whole',(0,0,.67),(-.499,.505,3.),2.1),
           ('litter',(-.26,-.19,.683),(-1.32,-.927,2.971),.588)]
if '伸枝' in s.name:
    # Inspect the actual meshes, including the junction with existing wood.
    # Painted colour in this view is the Blender preview of the summer base.
    for c in s.collection.children:
        c.hide_render=False
    for ob in s.objects:
        ob.hide_render=(not ob.name.startswith(('骨架','伸枝','互生叶')) or
                        str(ob.get('wl_asset','')).endswith(('-laurel-1','-laurel-2')))
    views=[('camphor',(3.32,4.02,9.52),(3.9,5.93,10.19),2.68),
           ('deciduous',(2.36,-1.29,9.54),(3.51,-2.62,11.91),2.93)]
    for ob in s.objects:
        if ob.hide_render or not ob.name.startswith('互生叶'):continue
        tip=ob.data.vertices[25].co
        centre=(ob.data.vertices[1].co+tip)*.5
        norm=(tip-centre).cross(ob.data.vertices[10].co-ob.data.vertices[9].co).normalized()
        views.append((ob.name.split()[-1],centre,centre+norm*2,.72))
for name,centre,pos,w in views:
    p=Vector(centre)
    cam.location=Vector(pos)+3*(Vector(pos)-p)
    cam.rotation_euler=(p-cam.location).to_track_quat('-Z','Y').to_euler()
    lens.ortho_scale=w
    s.render.resolution_percentage=100
    s.render.resolution_x=972;s.render.resolution_y=720
    s.render.filepath=str(out/(name+'.png'))
    bpy.ops.render.render(write_still=True)

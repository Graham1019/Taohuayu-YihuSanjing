"""Build a scaled physical sample board from editable Receiver materials.

Blender -b -t 1 --python-exit-code 1 -P palette.py -- <output> [METAL|CPU].
The rig lives outside production assets. The glsl verification camera uses
the same 2.5 x 1.25 m field, looking horizontally north.
"""
from pathlib import Path
import math,sys,bpy,json
from mathutils import Vector
src=Path(__file__).resolve().parent
sys.path.insert(0,str(src))
from cast import swatches
sys.path.insert(0,str(src.parents[1]/'tools'/'studio'))
import export
def build(dest,processor):
    dest=Path(dest).resolve()
    dest.mkdir(exist_ok=True,parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.name='材料校核 · 每块五十厘米'
    s.render.engine='CYCLES'
    s.cycles.samples=20
    s.cycles.max_bounces=3
    s.cycles.use_denoising=False
    if processor=='METAL':
        prefs=bpy.context.preferences.addons['cycles'].preferences
        prefs.compute_device_type='METAL';prefs.refresh_devices()
        for d in prefs.devices:d.use=d.type=='METAL'
        gpu=[d.name for d in prefs.devices if d.use]
        if not gpu:raise ValueError('Metal unavailable, use CPU')
        s.cycles.device='GPU'
    else:
        assert processor=='CPU'
        s.cycles.device='CPU'
        s.render.threads_mode='FIXED';s.render.threads=8
        gpu=[]
    s.render.resolution_percentage=100
    s.render.resolution_x=2560
    s.render.resolution_y=1280
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGB'
    s.view_settings.view_transform='Standard'
    s.view_settings.look='None'
    s.view_settings.exposure=0
    s.view_settings.gamma=1.
    s.world=bpy.data.worlds.new('中性天空')
    s.world.use_nodes=True
    bg=s.world.node_tree.nodes['Background']
    bg.inputs[0].default_value=(.46,.46,.46,1)
    bg.inputs[1].default_value=.79
    records=[]
    for i,(key,(name,du,dv,srgb)) in enumerate(swatches.items()):
        with bpy.data.libraries.load(str(src/'samples'/(key+'.blend')),link=False) as (a,b):
            b.materials=[name]
        mat=b.materials[0]
        mat['wl_kind']=[4,5,6,7,8,9,3,15][i]
        mat['wl_part']=-1.
        mat['wl_srgb']=[a/255 for a in bytes.fromhex(srgb)]
        # UVs stay in metres on the board. Convert to cycles with the
        # physical swatch pitch, exactly as in relief.glsl.
        tree=mat.node_tree
        scale=tree.nodes.new('ShaderNodeVectorMath');scale.operation='MULTIPLY'
        scale.inputs[1].default_value=(1./du,1./dv,1.)
        scale.location=(-1144,75)
        uv=tree.nodes.new('ShaderNodeTexCoord')
        uv.location=(-1397,66)
        tree.links.new(uv.outputs['UV'],scale.inputs[0])
        for n in ['Paint','Baked','Roughness']:
            t=tree.nodes[n]
            assert t.image.packed_file and t.image.colorspace_settings.name=='Non-Color'
            tree.links.new(scale.outputs[0],t.inputs[0])
        x=(i%4-1.5)*.59
        z=(.5-i//4)*.58
        corners=[(-.25,-.25),(.25,-.25),(.25,.25),(-.25,.25)]
        m=bpy.data.meshes.new(name)
        m.from_pydata([(x+u,0,z+v) for u,v in corners],[],[(0,1,2),(0,2,3)])
        l=m.uv_layers.new(name='米')
        for j,loop in enumerate(m.loops):
            a,c=corners[loop.vertex_index];l.data[j].uv=(a+.5*du,c+.5*dv)
        ob=bpy.data.objects.new(name,m)
        m.materials.append(mat)
        s.collection.objects.link(ob)
        ob['wl_asset']='verify/tiles'
        records.append(dict(id=key,name=name,centre=[x,z],pitch=[du,dv],srgb=srgb,kind=mat['wl_kind']))
    def sun(name,position,power):
        light=bpy.data.lights.new(name,'SUN');light.energy=power;light.angle=math.radians(2.)
        lamp=bpy.data.objects.new(name,light)
        lamp.location=position;lamp.rotation_euler=(-Vector(position)).to_track_quat('-Z','Y').to_euler()
        s.collection.objects.link(lamp)
        return lamp
    light=sun('斜光',(-.19934754,-.7826541,.589672),.91*math.pi)
    c=bpy.data.cameras.new('36 mm 横幅')
    c.sensor_width=36
    c.sensor_fit='HORIZONTAL'
    c.lens=36*3/2.5
    o=bpy.data.objects.new('样板正面',c)
    o.location=(0,-3,0);o.rotation_euler=(math.pi/2,0,0)
    s.collection.objects.link(o);s.camera=o
    vertical=2*math.degrees(math.atan(1.25/6))
    (dest/'board.txt').write_text(f'board @ 2 0 0 0 6.37 0 64 3 0 64 0 {vertical:.10f} empty\n')
    (dest/'transfer.json').write_text(json.dumps(dict(processor=processor,metal=gpu,tiles=records,
        view=s.view_settings.view_transform,exposure=s.view_settings.exposure,look=s.view_settings.look,
        display=s.display_settings.display_device,gamma=s.view_settings.gamma,
        balance=getattr(s.view_settings,'use_white_balance',False),
        physical_width=2.50,physical_height=1.25,side=.5),ensure_ascii=False,indent=2))
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Palette.blend'),compress=True)
    export.main(dest/'loops')
    for name in ('Cycles','Rake'):
        if name=='Rake':
            bg.inputs[1].default_value=.29
            light.rotation_euler=Vector((.938,.253,-.235)).to_track_quat('-Z','Y').to_euler()
            light.data.energy=8.6
        s.render.filepath=str(dest/(name+'.png'))
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':build(*sys.argv[sys.argv.index('--')+1:])

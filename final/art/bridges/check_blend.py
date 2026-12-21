"""Read-only Blender source check. -- out-dir [diagnostic-camera ...]."""
import json
import sys
from pathlib import Path
import bpy
from mathutils import Matrix, Vector
from bpy_extras.object_utils import world_to_camera_view

HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from short_arch import EAST, WEST

s=bpy.context.scene
B={'east':EAST,'west':WEST}[s['bridge']]
args=sys.argv[sys.argv.index('--')+1:]
path=Path(args[0]).resolve()
path.mkdir(parents=True,exist_ok=True)
worlds=json.loads((HERE.parent/'survey/cameras.json').read_text())['views']
x,z=B.origin
a,b=B.vector
to_world=Matrix(((a,b,0,x),(-b,a,0,-z),(0,0,1,0),(0,0,0,1)))
audit={'span':B.key,'scale':s.unit_settings.scale_length,'cameras':{}}
assert s.unit_settings.system=='METRIC' and audit['scale']==1.
for ob in s.objects:
    if ob.type!='CAMERA' or ob.name not in worlds:
        continue
    src=worlds[ob.name]
    s.camera=ob
    s.render.resolution_x=src['width']
    s.render.resolution_y=src['height']
    s.render.resolution_percentage=100
    focal=ob.data.lens/36*src['width']
    err=(to_world @ ob.matrix_world).to_translation()-Matrix(src['matrix_world']).to_translation()
    assert err.length<.001
    assert ob.data.sensor_fit=='HORIZONTAL' and abs(focal-src['fx_px'])<.01
    # Check a point at the centre of the rotated frame against an independent
    # evaluation from the original E/N/U camera; neither model is recentered.
    q=Vector((0.,0.,B.crest))
    p=Matrix(src['matrix_world']).inverted() @ (to_world @ q)
    uv=(src['cx_px']-src['fx_px']*p.x/p.z,src['cy_px']+src['fy_px']*p.y/p.z)
    st=world_to_camera_view(s,ob,q)
    offset=max(abs(uv[0]-st.x*src['width']),abs(uv[1]-(1.-st.y)*src['height']))
    assert offset < .05,(ob.name,offset)
    audit['cameras'][ob.name]=dict(image_px=list(ob['image_px']),eye_delta_mm=err.length*1000,
                                    projection_delta_px=offset)
obs=[o for o in s.objects if 'wl_asset' in o]
assert all(o.type=='MESH' and o.data.uv_layers.active and o.data.attributes.get('wl_color')
           and o.matrix_world.to_3x3().determinant()>0 for o in obs)
assert {o['wl_asset'] for o in obs}=={'bridges/'+B.key+'-'+k for k in 'smdf'}
audit.update(exported_objects=len(obs),unique_meshes=len({o.data.name for o in obs}),
             keyed_objects=sum(o.data.shape_keys is not None for o in obs),
             gn_objects=sum(any(m.type=='NODES' for m in o.modifiers) for o in obs),
             live_bevels=sum(any(m.type=='BEVEL' for m in o.modifiers) for o in obs),
             independent_insert=sum(o.get('wl_reference')=='panel/lotus-crest' for o in s.objects))
assert (audit['independent_insert']>0)==(B==EAST)
print(audit)
(path/(B.key+'.json')).write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n')
# A soft arch-side bounce makes the deeply shaded joints easy to inspect.
# This diagnostic light is temporary. No scene is saved, exported or cooked.
if len(args)>1:
    data=bpy.data.lights.new('桥下 · 验模补光','AREA')
    data.shape='DISK'
    data.size=7.
    data.energy=610.
    light=bpy.data.objects.new(data.name,data)
    s.collection.objects.link(light)
    light.location=(3.,4.,4.)
    light.rotation_euler=(Vector((0.,0.,.81))-light.location).to_track_quat('-Z','Y').to_euler()
    s.view_settings.exposure=1.
for name in args[1:]:
    cam=s.objects[name]
    s.camera=cam
    w,h=cam['image_px']
    s.render.resolution_x=w
    s.render.resolution_y=h
    s.render.resolution_percentage=75
    s.render.filepath=str(path/(B.key+'-'+name+'.png'))
    s.render.image_settings.file_format='PNG'
    bpy.ops.render.render(write_still=True)

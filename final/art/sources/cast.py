"""Rebake one or more original, editable reliefs with Cycles. Save flat packed data arrays."""
from pathlib import Path
import sys, json, hashlib
import numpy as np
import bpy

SIZE=512
swatches={
    'ashlar':('01 · 錾石',.64,.64,'858177'),
    'fir':('02 · 杉木',1.12,.48,'93694d'),
    'lacquer':('03 · 朱漆',1.12,.48,'863b2c'),
    'tile':('04 · 青瓦',.47,.47,'565b62'),
    'lime':('05 · 白灰',.85,.85,'dedad0'),
    'bronze':('06 · 旧铜',.36,.36,'b28a51'),
    'slate':('07 · 青板',.76,.76,'666361'),
    'bank':('08 · 岸石',.91,.91,'766961'),
}
def data(im):
    assert tuple(im.size)==(SIZE,SIZE) and im.colorspace_settings.name=='Non-Color'
    a=np.empty(SIZE*SIZE*4,np.float32)
    im.pixels.foreach_get(a)
    return a.reshape(SIZE,SIZE,4)
def cast(dst,save=None):
    dst=Path(dst).resolve();dst.mkdir(parents=True,exist_ok=True)
    s=bpy.context.scene;key=s['wl_swatch']
    high=s.objects['Relief'];low=s.objects['Receiver']
    mat=low.active_material
    nodes=mat.node_tree.nodes
    target=nodes['Baked']
    for l in list(target.outputs[0].links):mat.node_tree.links.remove(l)
    target.image=im=bpy.data.images.new('Normals '+key,SIZE,SIZE,alpha=False,float_buffer=False,is_data=True)
    im.colorspace_settings.name='Non-Color'
    for n in nodes:n.select=False
    target.select=True;nodes.active=target
    s.render.engine='CYCLES'
    s.cycles.samples=4;s.cycles.device='CPU'
    s.render.threads_mode='FIXED';s.render.threads=8
    bpy.ops.object.select_all(action='DESELECT')
    for ob in [high,low]:
        ob.hide_set(False);ob.hide_render=False;ob.select_set(True)
    bpy.context.view_layer.objects.active=low
    bpy.context.view_layer.update()
    height=max(abs(c[2]) for c in high.bound_box)
    if height>.018:raise ValueError('Relief exceeds 18 mm. Check units or adjust cage intentionally.')
    reach=max(.009,height+.002)
    s.render.bake.use_selected_to_active=True
    s.render.bake.cage_extrusion=reach
    s.render.bake.max_ray_distance=reach*2
    s.render.bake.margin=8
    assert bpy.ops.object.bake(type='NORMAL',normal_space='TANGENT',normal_r='POS_X',normal_g='POS_Y',normal_b='POS_Z',
        use_selected_to_active=True,cage_extrusion=reach,max_ray_distance=reach*2,use_clear=True,margin=8)=={'FINISHED'}
    nor=data(im)[:,:,:3]
    paint=data(nodes['Paint'].image)[:,:,0];rough=data(nodes['Roughness'].image)[:,:,0]
    if nor[:,:,2].min()<=.5 or nor[:,:,:2].std()<.0005:raise RuntimeError('Missed relief or empty bake')
    # Blender's row zero is v=0. GL uses the same convention. No implicit image flip.
    payload=np.stack([nor[:,:,0],nor[:,:,1],rough,paint],axis=-1)
    raw=np.clip(np.round(payload*255),0,255).astype('u1').tobytes()
    (dst/(key+'.rgba')).write_bytes(raw)
    def moments(a):
        return [round(float(t),6) for t in [a.min(),a.mean(),a.max(),a.std()]]
    record=dict(name=key,method='Cycles tangent +X +Y +Z',pitch=swatches[key][1:3],size=SIZE,
          cage_m=round(reach,7),high_faces=len(high.data.polygons),receiver_faces=len(low.data.polygons),
          channels='RG tangent XY | B roughness | A paint at 0.5 grey',sha256=hashlib.sha256(raw).hexdigest(),
          red=moments(nor[:,:,0]),green=moments(nor[:,:,1]),blue=moments(nor[:,:,2]),paint=moments(paint),roughness=moments(rough))
    print('CAST',record,flush=True)
    (dst/(key+'.json')).write_text(json.dumps(record,indent=2)+'\n')
    if save:
        high.select_set(False);high.hide_set(True);high.hide_render=True
        im.pack()
        normal=next(n for n in nodes if n.type=='NORMAL_MAP')
        mat.node_tree.links.new(target.outputs[0],normal.inputs['Color'])
        nodes.active=nodes['Paint']
        for area in bpy.context.screen.areas:
            if area.type=='VIEW_3D':
                r=area.spaces.active.region_3d;r.view_distance=1.1
                area.spaces.active.shading.color_type='TEXTURE'
        bpy.ops.wm.save_as_mainfile(filepath=str(Path(save).resolve()),compress=True)
if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    for path in args[1:]:
        bpy.ops.wm.open_mainfile(filepath=str(Path(path).resolve()))
        cast(args[0])

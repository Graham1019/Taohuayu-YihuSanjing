"""Build a new Quyuan tree without overwriting an artist's saved .blend.

All measurements are in metres, local E/N/Z. Existing material kind, pigment,
phase and UV semantics are preserved. See workflow.md for editing and export.
"""
import sys, argparse, json
from pathlib import Path
import bpy
from mathutils import Vector

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
sys.path.insert(0,str(here))
from atelier import Materials, collection, display, V, X, Y, Z, clear_browser_history
from habit import HABITS, SHORES
from lamina import Crown

def camera(tag,target,delta,span,rig):
    lens=bpy.data.cameras.new(tag)
    lens.type='ORTHO';lens.ortho_scale=span
    ob=bpy.data.objects.new(tag,lens);rig.objects.link(ob)
    ob.location=V(target)+V(delta)
    ob.rotation_euler=(-V(delta)).to_track_quat('-Z','Y').to_euler()
    return ob

def compose(opts):
    dst=opts.dest.resolve()
    if dst.exists():raise FileExistsError(dst)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name="风荷 · 羽枝" if opts.study else HABITS[opts.name][0]
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=1.
    s['axis']='local East, North, Up. Blender metres. Planting scale applied once in LotusGrove.'
    s['survey']='QY north landing. K1A1566, K1A1558. All twigs and roots reconstructed.'
    s['edit']='保留局部修形时直接从本文件导出。各分档共用原型原点。单独显示一个分档。'
    s.world=bpy.data.worlds.new('天空')
    s.world.use_nodes=True
    ambient=s.world.node_tree.nodes.get('Background')
    ambient.inputs[0].default_value=(.51,.631,.73,1.)
    ambient.inputs[1].default_value=.61
    rig=collection('02 · 镜头与光照')
    sun=bpy.data.lights.new("树隙",type='SUN')
    sun.energy=3.6;sun.angle=.091
    ob=bpy.data.objects.new("树隙",sun);rig.objects.link(ob)
    ob.rotation_euler=(.47124,-.73304,-.33161)
    name=opts.name
    label,_,scale,turn,root=HABITS[name]
    s['world_pivot']=root
    s['scale']=scale
    s['azimuth']=turn
    if opts.legacy:
        materials=Materials(opts.legacy.resolve())
    else:
        from materials import folio
        materials=folio(opts.folio)
    layers=collection('01 · '+label)
    for lod in range(1 if opts.study else 5):
        group=collection(f'L{lod} · '+label,layers)
        group.hide_render=lod>0
        if lod:
            bpy.context.view_layer.layer_collection.children[layers.name].children[group.name].hide_viewport=True
        crown=Crown(name,lod,getattr(materials,"profiles",None))
        crown.grow(one=opts.study)
        key=f'{name}-{lod}'
        if not opts.study:
            from stem import plant
            plant(name,lod,group,key,materials,bool(opts.legacy),crown)
        crown.finish(group,key,materials)
        if lod==0:
            focus=V((-.2868,2.2493,2.5448))
            shoot=min(crown.shots,key=lambda x:(x[0]+x[1]*.51-focus).length)
            s['tip_focus']=tuple(shoot[0]+shoot[1]*.51)
            s['tip_normal']=(-.243,1.,.357)
            s['tip_span']=1.138
            print('TIP',tuple(shoot[0]),tuple(shoot[1]),shoot[2],flush=True)
            camera('枝端',s['tip_focus'],(-2.43,10.,3.57),1.138,rig)
    if name=='qy-dawn' and not opts.legacy and not opts.study:
        from grafts import Graft
        landing=collection('03 · 水侧低枝')
        assert len(crown.grafts)==3
        for detail in range(4):
            group=collection(f'F{detail} · 湖面垂枝',landing)
            group.hide_render=detail>0
            if detail:
                bpy.context.view_layer.layer_collection.children[landing.name].children[group.name].hide_viewport=True
            tips=Graft(crown,detail)
            tips.finish(group,f'{name}-tips-{detail}',materials)
            if detail==0:
                s['tip_focus']=tuple(tips.hand)
                s['tip_normal']=(-.243,1.,.357)
                s['tip_span']=.796
                p,n=tips.macro
                s['macro_focus']=tuple(p)
                s['macro_normal']=tuple(n)
                s['macro_span']=.128
                print('HAND',tuple(tips.hand),'NEEDLE',tuple(p),tuple(n),flush=True)
                camera('羽枝',p,n*3.,.128,rig)
                camera('水侧枝',s['tip_focus'],(-2.43,10.,3.57),.796,rig)
    if opts.study:
        s.camera=camera('一枝',(.91,1.22,3.74),(-8.71,6.114,3.182),4.51,rig)
        s.render.resolution_x=1536;s.render.resolution_y=840
        centre=(.89,1.14,3.74);width=3.4
    else:
        x,y,z=SHORES[name]
        center,span=(9.14,20.12) if name=='qy-lee' else (8.65,18.83)
        s.camera=camera('隔岸',(.0,.0,center),(33*x,33*y,33*z),span,rig)
        camera('弓身',(.0,.0,center),(33*y,-33*x,33*z),span,rig)
        camera('根颈',(.0,.0,.407),(4*x,4*y,1.283),2.49,rig)
        s.render.resolution_x=900;s.render.resolution_y=1600
        centre=(0.,0.,8.51);width=16.
    s.render.resolution_percentage=100
    s.render.engine='CYCLES'
    s.cycles.samples=12;s.cycles.use_denoising=True;s.cycles.transparent_max_bounces=42
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_location=centre
            view.region_3d.view_distance=width
            view.region_3d.view_rotation=s.camera.rotation_euler.to_quaternion()
            view.shading.color_type='MATERIAL'
            view.shading.show_cavity=True
            view.shading.cavity_type='WORLD'
            view.overlay.show_extras=False
            view.overlay.show_floor=False
    dst.parent.mkdir(exist_ok=True,parents=True)
    clear_browser_history()
    bpy.ops.wm.save_as_mainfile(filepath=str(dst),compress=True)
    if opts.preview:
        s.render.filepath=str(dst.with_suffix('.png'))
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('dest',type=Path)
    source=p.add_mutually_exclusive_group(required=True)
    source.add_argument('--legacy',type=Path)
    source.add_argument('--folio',type=Path)
    p.add_argument('--name',choices=list(HABITS),default='qy-dawn')
    p.add_argument('--study',action='store_true')
    p.add_argument('--preview',action='store_true')
    compose(p.parse_args(sys.argv[sys.argv.index('--')+1:]))

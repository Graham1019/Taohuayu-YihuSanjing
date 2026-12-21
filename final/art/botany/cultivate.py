"""Build a new botanical master without touching previously edited .blend files.

blender -b -t 1 --factory-startup --python-exit-code 1 -P cultivate.py -- lotus new.blend
blender -b -t 1 --factory-startup --python-exit-code 1 -P cultivate.py -- trees new.blend --atlas path.rgba
blender -b -t 1 --factory-startup --python-exit-code 1 -P cultivate.py -- bank new.blend
"""
import argparse
from math import radians
from pathlib import Path
import sys
import bpy
from mathutils import Vector

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from atelier import Materials,collection,display

def compose(title,plant,layout,height,width,atlas,keys):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name=title
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=1.
    s['axis']='East +X   North +Y   Up +Z   waterline Z=0'
    s['planting']='See final/westlake/flora for placement, LOD, seasons and wind.'
    s['editing']='编辑 01 内单株局部网格和 02 叶片原型。仅有 wl_asset 的对象会进入 GL。'
    s['evidence']=getattr(plant,'EVIDENCE','T02/O02, _K1A1558/1566/1575. Crown interiors and inaccessible roots are estimates.')
    s.world=bpy.data.worlds.new('水岸散射光')
    s.world.use_nodes=True
    ambient=s.world.node_tree.nodes.get('Background')
    ambient.inputs[0].default_value=(.51,.631,.73,1.)
    ambient.inputs[1].default_value=.61
    library=collection('01 · 单株局部坐标  关闭眼睛仅隐藏原件')
    masters=collection('02 · 叶簇样片  仅作实例源') if atlas else None
    copies=collection('03 · 夏季分株预览  不导出')
    rig=collection('04 · 镜头与照明  不导出')
    materials=Materials(atlas)
    if masters:
        plant.setup(masters,materials)
    levels=[collection(f'L{i} · '+t,library) for i,t in enumerate(('近看','步道','池畔','对岸','远处'))]
    for k,name in enumerate(keys):
        loc=layout[k]
        for lod in range(len(levels)):
            group=collection(f'{plant.LABELS[name]}  {name}-{lod}',levels[lod])
            plant.create(name,lod,group,materials)
            if lod==0:
                display(group,plant.LABELS[name],loc,copies)
        print('SPECIMEN',name,flush=True)
    # Source collections are part of the active layer for evaluated export.
    # Only the separate contact sheet uses translations.
    bpy.context.view_layer.update()
    layer=bpy.context.view_layer.layer_collection
    for group in (library,masters):
        if group:
            layer.children[group.name].hide_viewport=True
            group.hide_render=True
    sun=bpy.data.lights.new('午后 · 树梢',type='SUN')
    sun.energy=3.6;sun.angle=.091
    ob=bpy.data.objects.new('西侧散射',sun);rig.objects.link(ob)
    ob.rotation_euler=tuple(radians(v) for v in (27,-42,-19))
    def camera(label,aim,dir,width):
        cam=bpy.data.cameras.new(label)
        cam.type='ORTHO';cam.ortho_scale=width
        obj=bpy.data.objects.new(label,cam);rig.objects.link(obj)
        obj.location=Vector(aim)+Vector(dir)
        obj.rotation_euler=(-Vector(dir)).to_track_quat('-Z','Y').to_euler()
        return obj
    s.camera=camera('分株 · 正面', (0,0,height*.5),(width*.096,-width*2,.76*width),width)
    camera('分株 · 俯视', (0,0,height*.5),(0,0,width*2),width)
    camera('分株 · 背面', (0,0,height*.5),(-width*.19,width*2,.33*width),width)
    for j,key in enumerate(keys):
        p=Vector(layout[j])+Vector((0.,0.,height*.486))
        cap=max(1.61,height*1.33)
        camera('标本 · '+plant.LABELS[key],p,(-cap*.49,-2.*cap,.73*cap),cap)
        if hasattr(plant,'DETAIL'):
            at,d,span=plant.DETAIL[key]
            camera('莲穴 · '+plant.LABELS[key],Vector(layout[j])+Vector(at),d,span)
    s.render.engine='CYCLES'
    s.cycles.samples=8
    s.cycles.use_denoising=True
    s.cycles.transparent_max_bounces=22
    s.render.resolution_x=1800;s.render.resolution_y=900
    s.render.resolution_percentage=100
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_distance=width*.73
            space.region_3d.view_location=(0,0,height*.5)
            space.region_3d.view_rotation=s.camera.rotation_euler.to_quaternion()
            space.shading.color_type='MATERIAL'
            space.shading.show_cavity=True
            space.shading.cavity_type='WORLD'
            space.overlay.show_extras=False
            space.overlay.show_floor=False
    return s

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('suite',choices=['lotus','trees','bank','roses','gate','avenue','scrub','heel','spindles','pods','verge','goldrush','hoarfrost','ridge','bough'])
    parser.add_argument('dst',type=Path)
    parser.add_argument('--atlas',type=Path)
    parser.add_argument('--only',nargs='+')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    dst=args.dst.resolve()
    if dst.exists():
        raise FileExistsError(dst)
    if args.suite=='lotus':
        import nelumbo
        keys=args.only or nelumbo.KEYS
        if args.only:
            loc=[((i-(len(keys)-1)*.5)*.99,0,0) for i in range(len(keys))]
        else:
            loc=[(-2.88,-1.29,0),(-1.89,-1.29,0),(-.98,-1.29,0),
                 (-.83,1.34,0),(.08,1.34,0),(1.12,1.34,0),
                 (2.76,-1.29,0),(1.96,-1.29,0),(.91,-1.29,0),
                 (-2.69,1.17,0),(2.69,1.17,0),(-1.69,1.17,0),(.04,-1.29,0)]
        compose('曲院 · 水上新荷与残梗',nelumbo,loc,1.61,max(6.89,len(keys)*1.09 if args.only else 0),None,keys)
    elif args.suite=='bough':
        if not args.atlas:raise ValueError('--atlas is required for bough')
        import prostrate
        compose('跨虹 · 水上卧树',prostrate,[(-8.03,0.,0.)],7.39,22.681,args.atlas,['prostrate'])
    elif args.suite=='ridge':
        import bracken
        compose('九曜山 · 林带与枯叶',bracken,[(-.38,0.,0.),(.38,0.,0.),
                                     (-.085,-.285,.013),(.085,-.285,.013)],.25,1.57,None,bracken.KEYS)
    elif args.suite=='hoarfrost':
        import hoarfrost
        compose('断桥 · 悬铃木碎梢',hoarfrost,[(-4.583,.381,-4.367)],3.798,9.16,None,hoarfrost.KEYS)
    elif args.suite=='goldrush':
        import goldrush
        compose('玉带过孔 · 湖岸秋苇',goldrush,[(0.,0.,0.)],1.529,3.846,None,goldrush.KEYS)
    elif args.suite=='verge':
        import verge
        compose('洪春 · 石座土坡',verge,[(0.,0.,0.),(-.36,-.35,0.),(0.,-.35,0.),(.47,-.35,0.)],.245,6.27,None,verge.KEYS)
    elif args.suite=='pods':
        import seeds
        compose('岳湖 · 结实莲房',seeds,[(-.286,0,0),(.286,0,0)],.884,2.51,None,seeds.KEYS)
    elif args.suite=='spindles':
        import spindles
        compose('玉带 · 岸内残荷',spindles,[(-1.12,0,0),(-.38,0,0),(.38,0,0),(1.12,0,0)],.75,3.32,None,spindles.KEYS)
    elif args.suite=='heel':
        import foothold
        compose('苏堤 · 岸边嵌石',foothold,[(-1.118,0,0),(-.097,0,0),(1.132,0,0)],.012,3.68,None,foothold.KEYS)
    elif args.suite=='scrub':
        import scrub
        if not args.atlas: raise ValueError('--atlas is required for scrub')
        compose('池岸与林缘 · 近地灌丛',scrub,[(-.89,0,0),(.89,0,0)],.93,3.85,args.atlas,scrub.KEYS)
    elif args.suite=='avenue':
        import avenue
        keys=args.only or avenue.KEYS
        loc=[((j%4-1.5)*6.78,5.8 if j<4 else -6.7,0.) for j in range(len(keys))]
        compose('苏堤与柳浪 · 行道树骨架',avenue,loc,7.34,31,None,keys)
    elif args.suite=='gate':
        import gate_tree
        if not args.atlas: raise ValueError('--atlas is required for gate')
        compose('南屏 · 山门古樟',gate_tree,[(0.,0.,0.)],14.5,27.6,args.atlas,['elder'])
    elif args.suite=='roses':
        import ramblers
        keys=args.only or ramblers.KEYS
        loc=[((j-(len(keys)-1)*.5)*1.67,0,0) for j in range(len(keys))]
        compose('花港 · 鱼池垂枝与月季',ramblers,loc,1.36,max(3.67,1.77*len(keys)),None,keys)
    elif args.suite=='bank':
        import riparian
        keys=args.only or riparian.KEYS
        loc=[(-2.36,1.15,0),(-.86,1.15,0),(.653,1.15,0),(2.11,1.15,0),
             (-1.59,-1.38,0),(0,-1.38,0),(1.68,-1.38,0)]
        compose('曲院 · 水脚与客土',riparian,loc,.63,6.79,None,keys)
    else:
        import arbor
        keys=args.only or arbor.KEYS
        loc=[((i-(len(keys)-1)*.5)*15,0,0) for i in range(len(keys))]
        compose('曲院 · 临水冠形',arbor,loc,17.7,max(37,len(keys)*15.2),args.atlas,keys)
    dst.parent.mkdir(exist_ok=True,parents=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(dst),compress=True)

if __name__=='__main__':
    main()

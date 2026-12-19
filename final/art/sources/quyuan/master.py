"""Build the first packed east-bay material master, never overwrite edits.

blender -b --factory-startup -t 1 -P master.py -- <carved> <new directory>
Runtime recooks only need the saved blend and pack.py.
"""
import json, sys, struct, math, zlib
from pathlib import Path
import bpy
from mathutils import Vector

src = Path(__file__).resolve().parent
sys.path.insert(0,str(src.parents[2]/'tools'/'studio'))
import export

def png(file, raw, side=512):
    def block(name, a):
        return struct.pack('>I',len(a)) + name + a + struct.pack('>I',zlib.crc32(name+a))
    assert len(raw)==side**2*4
    rows=b''.join(b'\0'+raw[i*side*4:(i+1)*side*4] for i in reversed(range(side)))
    file.write_bytes(b'\x89PNG\r\n\x1a\n'+block(b'IHDR',struct.pack('>IIBBBBB',side,side,8,6,0,0,0))
                     +block(b'IDAT',zlib.compress(rows,8))+block(b'IEND',b''))

def material(entry,path):
    art=bpy.data.materials.new(entry['label'])
    art.use_nodes=True
    graph=art.node_tree
    line=graph.links.new
    def node(what,x,y):
        item=graph.nodes.new('ShaderNode'+what)
        item.location=(x,y)
        return item
    graph.nodes.clear()
    out=node('OutputMaterial',920,300)
    paint=node('BsdfPrincipled',542,300)
    line(paint.outputs[0],out.inputs[0])
    tex=node('TexCoord',-1350,185)
    scale=node('VectorMath',-1100,185)
    scale.operation='MULTIPLY'
    du,dv=entry['repeat']
    scale.inputs[1].default_value=(1./du,1./dv,1.)
    scale.label='米 → 循环'
    line(tex.outputs['UV'],scale.inputs[0])
    normal=node('NormalMap',238,-151)
    line(normal.outputs[0],paint.inputs['Normal'])
    def image(file,x,y,space):
        im=bpy.data.images.load(str(file))
        im.alpha_mode='CHANNEL_PACKED'
        im.colorspace_settings.name=space
        im.pack()
        im.filepath='//'+file.name
        for layer in im.packed_files:layer.filepath=im.filepath
        mat=node('TexImage',x,y)
        mat.image=im
        mat.interpolation='Linear'
        line(scale.outputs[0],mat.inputs['Vector'])
        return mat
    if entry['key']=='raw':
        # Unmodified Poly Haven reference solely for the adjacent visual test.
        for key,dest,y in [('col',paint.inputs['Base Color'],620),
                           ('rough',paint.inputs['Roughness'],285),
                           ('nor_gl',normal.inputs['Color'],-100)]:
            tile=image(src/'wood'/f'fine_grained_wood_{key}_1k.png',-673,y,'sRGB' if key=='col' else 'Non-Color')
            line(tile.outputs[0],dest)
        return art
    linear=[(a/255.)**2.18 for a in bytes.fromhex(entry['color'])]
    art['wl_kind']=[5,5,5,6,7,4,4,5][entry['index']-17]
    art['wl_part']=float(520+entry['index']-17)
    art['wl_srgb']=[a/255. for a in bytes.fromhex(entry['color'])]
    art.diffuse_color=(*linear,1.)
    tab=image(path,-832,175,'Non-Color')
    tab.name='Data'
    tab.image['tile_key']=entry['key']
    tab.image['pitch_m']=entry['repeat']
    tab.image['layer']=entry['index']
    tab.label='XY 法线 · B 粗糙度 · A 反射率 × ½'
    sep=node('SeparateColor',-503,35)
    line(tab.outputs[0],sep.inputs[0])
    line(sep.outputs[2],paint.inputs['Roughness'])
    albedo=node('VectorMath',-147,470)
    albedo.operation='SCALE'
    albedo.inputs[0].default_value=tuple(2.*c for c in linear)
    line(tab.outputs[1],albedo.inputs['Scale'])
    line(albedo.outputs[0],paint.inputs['Base Color'])
    # Decode the two positive-green tangent components; the relief is shallow.
    rgb=node('CombineColor',-141,-180)
    for j in (0,1):line(sep.outputs[j],rgb.inputs[j])
    rgb.inputs[2].default_value=1.
    line(rgb.outputs[0],normal.inputs[1])
    return art

def create(folder,output):
    output.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name='东檐材料校核 · 每片五十厘米'
    s.unit_settings.system='METRIC'
    s.render.engine='CYCLES'
    s.cycles.samples=24
    s.cycles.use_denoising=False
    s.cycles.max_bounces=2
    s.cycles.device='CPU'
    s.render.threads_mode='FIXED'
    s.render.threads=8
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
    tiles=json.loads((folder/'tiles.json').read_text(encoding='utf-8'))
    items=[dict(key='raw',label='原样 • Fine Grained Wood',repeat=[.60,.60])]+tiles
    data=[]
    plates=[]
    for i,t in enumerate(items):
        p=output/(t['key']+'.png')
        if i:png(p,(folder/(t['key']+'.rgba')).read_bytes())
        mat=material(t,p)
        x=(i%4-1.5)*.59
        z=(.5-i//4)*.58
        du,dv=t['repeat']
        corners=[(-.25,-.25),(.25,-.25),(.25,.25),(-.25,.25)]
        mesh=bpy.data.meshes.new(t['key'])
        mesh.from_pydata([(x+u,0,z+v) for u,v in corners],[],[(0,1,2),(0,2,3)])
        uv=mesh.uv_layers.new(name='米')
        for j,loop in enumerate(mesh.loops):
            a,b=corners[loop.vertex_index]
            uv.data[j].uv=(a+.5*du,b+.5*dv)
        obj=bpy.data.objects.new(t['label'],mesh)
        mesh.materials.append(mat)
        s.collection.objects.link(obj)
        if i:
            data.append(dict(id=t['key'],layer=i-1,name=t['label'],centre=[x,z],pitch=[du,dv],
                           srgb=t['color'],kind=mat['wl_kind']))
            plates.append(obj)
    sun=bpy.data.lights.new('斜光','SUN')
    sun.energy=.91*math.pi
    sun.angle=math.radians(2.)
    lamp=bpy.data.objects.new('日光',sun)
    lamp.location=(-.19934754,-.7826541,.589672)
    lamp.rotation_euler=(-Vector(lamp.location)).to_track_quat('-Z','Y').to_euler()
    s.collection.objects.link(lamp)
    cam=bpy.data.cameras.new('正视')
    cam.sensor_width=36
    cam.sensor_fit='HORIZONTAL'
    cam.lens=36*3/2.5
    c=bpy.data.objects.new('材料样板',cam)
    c.location=(0,-3,0)
    c.rotation_euler=(math.pi/2,0,0)
    s.collection.objects.link(c)
    s.camera=c
    vertical=2*math.degrees(math.atan(1.25/6))
    (output/'board.txt').write_text(f'board @ 2 0 0 0 6.37 0 64 3 0 64 0 {vertical:.10f} empty\n')
    (output/'transfer.json').write_text(json.dumps(dict(processor='CPU',tiles=data,
        physical_width=2.5,physical_height=1.25,side=.5),ensure_ascii=False,indent=2),encoding='utf8')
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(output/'BaySurfaces.blend'),compress=True,relative_remap=False)
    for tag in ('Cycles','Rake'):
        if tag=='Rake':
            bg.inputs[1].default_value=.29
            lamp.rotation_euler=Vector((.938,.253,-.235)).to_track_quat('-Z','Y').to_euler()
            sun.energy=8.6
        s.render.filepath=str(output/(tag+'.png'))
        bpy.ops.render.render(write_still=True)
    # Only on the transient export copy. Omit the leftmost raw comparator,
    # which has neither an engine slot nor a production texture in WLT1.
    for obj in plates:obj['wl_asset']='verify/tiles'
    export.main(output/'loops')

if __name__=='__main__':
    create(*(Path(s).resolve() for s in sys.argv[sys.argv.index('--')+1:]))

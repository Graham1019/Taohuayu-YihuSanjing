"""Metric mineral sample for the landing, Poly Haven Granite Tile 03.

Blender -b -P granite.py -- <3 verified 2k PNGs in a folder> <new directory>
Or use the packed offcut as input: -- <StoneTests.blend> <new directory>
Only the offcut is used, with no tiling pattern or mortar from the scan.
A single stone measures 640 samples at a pitch of 1802 mm / 2048 samples.
"""
import hashlib
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector
import numpy as np

root=Path(__file__).resolve().parent
sys.path.insert(0,str(root))
import master

checksums={
    'diff':'8fe7eb4fde80d9b324f3bf17a78fd068a618938601ada7026901abd9cc500bb0',
    'nor_gl':'03626fabe4a753480ce00f6800b03496a18f2cdec175c5cd42c7dd662ba82eed',
    'rough':'faf5a67c474f251b1e551089598318f927ce8ae7bc127f180b9d2c2391ee8bfe',
}
pitch=1.802/4.

def read(im,side):
    assert tuple(im.size)==(side,side)
    a=np.empty((side,side,4),np.float32)
    im.pixels.foreach_get(a.ravel())
    return a

def crop(folder,out):
    result={}
    if folder.suffix=='.blend':
        with bpy.data.libraries.load(str(folder),link=False) as (src,dst):
            dst.images=['stone.'+name for name in checksums]
        for (name,sha),im in zip(checksums.items(),dst.images):
            if (not im or not im.packed_file or tuple(im.size)!=(640,640)
                    or im['original_sha256']!=sha or tuple(im['offset_bottom_left_px'])!=(704,192)
                    or im.colorspace_settings.name!=('sRGB' if name=='diff' else 'Non-Color')):
                raise ValueError('Invalid packed mineral sample '+name)
            result[name]=im
        return result
    for name,sha in checksums.items():
        path=folder/f'granite_tile_03_{name}_2k.png'
        assert hashlib.sha256(path.read_bytes()).hexdigest()==sha
        src=bpy.data.images.load(str(path))
        src.colorspace_settings.name='Non-Color'
        data=read(src,2048)[192:832,704:1344,:].copy()
        bpy.data.images.remove(src)
        data[:,:,3]=1.
        path=out/(name+'.png')
        master.png(path,np.rint(data*255).astype(np.uint8).tobytes(),640)
        im=bpy.data.images.load(str(path))
        im.name='stone.'+name
        im.colorspace_settings.name='sRGB' if name=='diff' else 'Non-Color'
        im.pack()
        im.filepath='//'+path.name
        for layer in im.packed_files:layer.filepath=im.filepath
        im['original_sha256']=sha
        im['offset_bottom_left_px']=(704,192)
        result[name]=im
    return result

def periodic(a,axis):
    a=a.swapaxes(axis,0)
    assert len(a)==640
    t=(np.arange(128,dtype='d')[:,None,None]+.5)/128
    fade=t*t*t*(10.-15.*t+6.*t*t)
    mix=(1.-fade)*a[512:]+fade*a[:128]
    core=a[64:576].copy()
    core[-64:]=mix[:64]
    core[:64]=mix[64:]
    return core.swapaxes(axis,0)

def surface(images):
    # Preserve one shared phase between minerals, normal field and finish.
    src={k:read(im,640).astype('d') for k,im in images.items()}
    # Blender 5.3 returns byte-backed im.pixels as encoded samples, unlike
    # the float-backed 16-bit sources used in fibres.py and dawn.py.
    rgb=src['diff'][:,:,:3]
    if not images['diff'].is_float:
        rgb=np.where(rgb>.04045,((rgb+.055)/1.055)**2.4,rgb/12.92)
    y=rgb@np.array([.2126,.7152,.0722])
    xy=src['nor_gl'][:,:,:2]*2.-1.
    xy-=xy.mean((0,1))
    rough=src['rough'][:,:,0]
    # Keep the cleft structure. The hard outdoor tread was dressed and
    # rubbed smooth, its gloss is not that of the unprepared sample.
    rough=.731+(rough-rough.mean())*3.74
    value=1.+.664*(y/y.mean()-1.)
    data=periodic(periodic(np.dstack((.5*xy+.5,rough,value*.5)),0),1)
    data[:,:,3]*=.5/data[:,:,3].mean()
    return np.rint(np.clip(data,0.,1.)*255).astype(np.uint8)

def test(folder,out):
    out.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.name='石样 · 每块五十厘米 · 原样与加工'
    sc.unit_settings.system='METRIC'
    originals=crop(folder,out)
    data=surface(originals)
    print('mineral means',data.mean((0,1)),'std',data.std((0,1)),flush=True)
    plate=out/'granite.png'
    master.png(plate,data.tobytes())
    (out/'granite.rgba').write_bytes(data.tobytes())
    original=bpy.data.materials.new('原石 · Granite Tile 03')
    original.use_nodes=True
    original['source']='https://polyhaven.com/a/granite_tile_03'
    original['credit']='Charlotte Baglioni · Poly Haven · CC0'
    graph=original.node_tree
    bs=graph.nodes.get('Principled BSDF')
    bs.location=(230,200)
    graph.nodes.get('Material Output').location=(620,200)
    normal=graph.nodes.new('ShaderNodeNormalMap')
    normal.location=(-40,-354)
    graph.links.new(normal.outputs[0],bs.inputs['Normal'])
    for j,(name,im) in enumerate(originals.items()):
        tex=graph.nodes.new('ShaderNodeTexImage')
        tex.image=im
        tex.location=(-466,514-j*372)
        socket={'nor_gl':normal.inputs['Color'],'diff':bs.inputs['Base Color'],
                'rough':bs.inputs['Roughness']}[name]
        graph.links.new(tex.outputs[0],socket)
    cut=master.material(dict(key='granite',index=22,label='踏步石 · 去缝与定色',
                             color='94928a',repeat=(pitch,pitch)),plate)
    for i,material in enumerate((original,cut)):
        mesh=bpy.data.meshes.new(material.name)
        corners=[(-.25,-.25),(.25,-.25),(.25,.25),(-.25,.25)]
        mesh.from_pydata([((i-.5)*.535+x,0,z) for x,z in corners],[],[(0,1,2),(0,2,3)])
        uv=mesh.uv_layers.new(name='UV')
        for j,loop in enumerate(mesh.loops):
            u,v=corners[loop.vertex_index]
            uv.data[j].uv=(u+.5*pitch,v+.5*pitch) if i else (.5+u/(1.25*pitch),.5+v/(1.25*pitch))
        mesh.materials.append(material)
        sc.collection.objects.link(bpy.data.objects.new(material.name,mesh))

    sc.world=bpy.data.worlds.new('灰天')
    sc.world.use_nodes=True
    bg=sc.world.node_tree.nodes['Background']
    bg.inputs[0].default_value=(.46,.46,.46,1)
    bg.inputs[1].default_value=.79
    sun=bpy.data.lights.new('日光','SUN')
    sun.energy=.91*math.pi
    sun.angle=math.radians(2.)
    lamp=bpy.data.objects.new('斜光',sun)
    lamp.rotation_euler=Vector((.19934754,.7826541,-.589672)).to_track_quat('-Z','Y').to_euler()
    sc.collection.objects.link(lamp)
    view=bpy.data.cameras.new('正视')
    view.type='ORTHO'
    view.ortho_scale=1.088
    cam=bpy.data.objects.new('等尺度对照',view)
    sc.collection.objects.link(cam)
    cam.location=(0,-3,0)
    cam.rotation_euler=(math.pi/2,0,0)
    sc.camera=cam
    sc.render.engine='CYCLES'
    sc.cycles.samples=16
    sc.cycles.use_denoising=False
    sc.cycles.max_bounces=1
    sc.cycles.device='CPU'
    sc.render.resolution_x,sc.render.resolution_y=1728,864
    sc.render.resolution_percentage=100
    sc.render.threads_mode='FIXED'
    sc.render.threads=8
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    sc.view_settings.view_transform='Standard'
    sc.view_settings.look='None'
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'StoneTests.blend'),compress=True,relative_remap=False)
    for tag in ('Diffuse','Rake'):
        if tag=='Rake':
            bg.inputs[1].default_value=.29
            lamp.rotation_euler=Vector((.938,.253,-.235)).to_track_quat('-Z','Y').to_euler()
            sun.energy=8.6
        sc.render.filepath=str(out/(tag+'.png'))
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    test(*(Path(s).resolve() for s in sys.argv[sys.argv.index('--')+1:]))

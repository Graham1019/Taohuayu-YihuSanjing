"""Two reference pieces at measured scale and a band-limited surface bake.

Run in Blender with -- [folder containing cedar/ and walnut/] [new output].
Only the original construction needs external images. Recooking reads the
six packed images in FibreTests.blend and leaves the scene untouched.
"""
import hashlib
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector
import numpy as np

maps=('diff','nor_gl','rough')
sources={
    'walnut':('natural_walnut_veneer',1.0,'Jenelle van Heerden',(
        '9144d7d27734ebca438990d4fb7e8a49ffb6ca0dc18b6903af5eeca9caf687b0',
        '1bc1a08f06aae075d4a165557a8105a1af8dbdb5f5c0298df464fa20417825a8',
        '1e32235f1d6e08f2e4bfffcfbb8cd1e92137327db50a1789c6ba1b0c54890a5c')),
    'cedar':('chinese_cedar_bark',2.27,'Charlotte Baglioni',(
        'd6d6fe4000eb55cec03287d79914a642365248fec46d9350f01b54cadd865ffd',
        'a42cd1bf341be6503c618c8d3db5bae682f719ef6eac143f826fa58796e47e84',
        'f31ffc99bea813fff1f73c136cf592c5e450e96e22c6bb31717a999369573aee')),
}

def space(channel):
    return 'sRGB' if channel=='diff' else 'Non-Color'

def create(inputs,out):
    out.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.name='木质纤维 · 等尺度对照 · 每块 66 厘米'
    sc.unit_settings.system='METRIC'
    for index,(name,(slug,span,artist,digests)) in enumerate(sources.items()):
        piece=bpy.data.materials.new(slug)
        piece.use_nodes=True
        piece['source']='https://polyhaven.com/a/'+slug
        piece['credit']=artist+' · Poly Haven · CC0'
        piece['repeat_m']=span
        graph=piece.node_tree
        bs=graph.nodes.get('Principled BSDF')
        bs.location=(230,200)
        graph.nodes.get('Material Output').location=(620,200)
        normal=graph.nodes.new('ShaderNodeNormalMap')
        normal.location=(-40,-354)
        graph.links.new(normal.outputs[0],bs.inputs['Normal'])
        for j,(channel,sha) in enumerate(zip(maps,digests)):
            path=inputs/name/f'{slug}_{channel}_1k.png'
            assert hashlib.sha256(path.read_bytes()).hexdigest()==sha,path
            im=bpy.data.images.load(str(path))
            im.name=name+'.'+channel
            im.colorspace_settings.name=space(channel)
            im.pack()
            im.filepath='//'+path.name
            for layer in im.packed_files:layer.filepath=im.filepath
            assert im.packed_file and tuple(im.size)==(1024,1024)
            tex=graph.nodes.new('ShaderNodeTexImage')
            tex.image=im
            tex.location=(-466,514-j*372)
            socket={'nor_gl':normal.inputs['Color'],'diff':bs.inputs['Base Color'],
                    'rough':bs.inputs['Roughness']}[channel]
            graph.links.new(tex.outputs[0],socket)
        x=(index-.5)*.68
        coords=[(-.33,-.33),(.33,-.33),(.33,.33),(-.33,.33)]
        board=bpy.data.meshes.new(name)
        board.from_pydata([(x+u,0,v) for u,v in coords],[],[(0,1,2),(0,2,3)])
        uv=board.uv_layers.new(name='UV')
        for j,loop in enumerate(board.loops):
            p,q=coords[loop.vertex_index]
            uv.data[j].uv=(.5+p/span,.5+q/span)
        board.materials.append(piece)
        sc.collection.objects.link(bpy.data.objects.new(slug,board))

    sc.world=bpy.data.worlds.new('灰天')
    sc.world.use_nodes=True
    bg=sc.world.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.46,.46,.46,1)
    bg.inputs[1].default_value=.764
    sun=bpy.data.lights.new('日光','SUN')
    sun.energy=math.pi*.977
    sun.angle=.035
    lamp=bpy.data.objects.new('斜光',sun)
    lamp.rotation_euler=Vector((.321,.784,-.49)).to_track_quat('-Z','Y').to_euler()
    sc.collection.objects.link(lamp)
    view=bpy.data.cameras.new('正视')
    view.type='ORTHO'
    view.ortho_scale=1.391
    cam=bpy.data.objects.new('全幅对照',view)
    sc.collection.objects.link(cam)
    cam.location=(0,-3,0)
    cam.rotation_euler=(math.pi/2,0,0)
    sc.camera=cam
    sc.render.engine='CYCLES'
    sc.cycles.samples=24
    sc.cycles.use_denoising=False
    sc.cycles.max_bounces=1
    sc.cycles.device='CPU'
    sc.render.resolution_x,sc.render.resolution_y=1920,960
    sc.render.resolution_percentage=100
    sc.render.threads_mode='FIXED'
    sc.render.threads=8
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    sc.view_settings.view_transform='Standard'
    sc.view_settings.look='None'
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'FibreTests.blend'),compress=True,relative_remap=False)
    for tag in ('Diffuse','Rake'):
        if tag=='Rake':
            bg.inputs[1].default_value=.21
            lamp.rotation_euler=Vector((.89,.219,-.381)).to_track_quat('-Z','Y').to_euler()
            sun.energy=9.35
        sc.render.filepath=str(out/(tag+'.png'))
        bpy.ops.render.render(write_still=True)

def channels(name):
    path=Path(__file__).resolve().with_name('FibreTests.blend')
    with bpy.data.libraries.load(str(path),link=False) as (src,dst):
        dst.images=[name+'.'+k for k in maps]
    result=[]
    for im,key in zip(dst.images,maps):
        assert im.packed_file and im.colorspace_settings.name==space(key)
        if key=='diff':
            assert im.is_float, 'The 16-bit wood pigment must be scene-linear on read'
        assert tuple(im.size)==(1024,1024)
        raw=np.empty(1024**2*4,dtype=np.float32)
        im.pixels.foreach_get(raw)
        result.append(raw.reshape(1024,1024,4).astype('d'))
    return result

def highpass(a,metres,name):
    """Periodic Gaussian. Reject the source trunk shape and baked long gradients."""
    w=2*math.pi*metres*len(a)/sources[name][1]
    y=np.fft.fftfreq(len(a))[:,None]*w
    x=np.fft.rfftfreq(len(a))[None,:]*w
    low=np.fft.irfft2(np.fft.rfft2(a)*np.exp(-.5*(x*x+y*y)))
    return a-low

def surface(name):
    """RG slope in the scan frame, B roughness, A linear value divided by two."""
    rgb,normal,rough=channels(name)
    y=rgb[:,:,:3]@np.array([.2126,.7152,.0722])
    z=np.log(np.maximum(y,.004))
    xy=2*normal[:,:,:2]-1
    cedar=name=='cedar'
    sigma=.013 if cedar else .018
    if cedar:
        for k in range(2):
            xy[:,:,k]=highpass(xy[:,:,k],sigma,name)
    else:
        xy-=xy.mean(axis=(0,1))
    value=np.exp(np.clip(highpass(z,sigma,name),-1.2,.61))
    value/=value.mean()
    xy*=np.minimum(1.,.978/np.maximum(1.e-5,np.linalg.norm(xy,axis=2,keepdims=True)))
    tile=np.dstack((.5*xy+.5,rough[:,:,0],.5*value))
    if not cedar:
        # Integrate the footprint once in linear space before the 512² bank.
        tile=tile.reshape(512,2,512,2,4).mean(axis=(1,3))
    assert np.isfinite(tile).all() and tile.min()>=0. and tile.max()<=1.
    return np.rint(tile*255).astype(np.uint8)

if __name__=='__main__':
    create(*(Path(s).resolve() for s in sys.argv[sys.argv.index('--')+1:]))

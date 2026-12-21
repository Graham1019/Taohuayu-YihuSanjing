"""Read two planted Camphor instances and rebuild an editable, isolated crown for Blender.

Use the original L0 for measurements. No edits to Grove.blend or any other tree.
"""
import argparse
from pathlib import Path
import sys
sys.dont_write_bytecode=True
import numpy as np
import bpy
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from stock import Stock


def angles(vertices,faces):
    v=vertices[faces]
    cross=np.cross(v[:,1,:3]-v[:,0,:3],v[:,2,:3]-v[:,0,:3])
    dot=np.sum(cross*v[:,:,3:6].sum(1),axis=1)
    faces[dot<0]=faces[dot<0][:,[0,2,1]]
    return faces


class Group:
    """Store the visible tree as editable organs. Keep all original UV seams."""
    def __init__(self,kind):
        self.kind=kind
        self.v=[]
        self.f=[]
        self.idx=0

    def add(self,values,faces):
        faces=np.array(faces,dtype=np.int32)
        data=np.array(values,dtype=np.float32)
        if not len(faces):return
        if not np.all(data[:,11]==self.kind):raise ValueError(self.kind)
        self.v.append(data)
        self.f.append(angles(data,faces)+self.idx)
        self.idx+=len(data)

    def patch(self,patch):
        self.add(patch.data,patch.triangles)

    def finish(self,name,layer,key,materials):
        from atelier import object_for,attribute
        if not self.v:return 0
        verts=np.vstack(self.v);faces=np.vstack(self.f)
        use,idx=np.unique(faces.ravel(),return_inverse=True)
        verts=verts[use];faces=idx.reshape(-1,3).astype('i')
        me=bpy.data.meshes.new(name)
        me.from_pydata(verts[:,:3].tolist(),[],faces.tolist())
        me.update()
        if me.validate(verbose=False):raise ValueError(f'Blender repaired {name}')
        me.materials.append(materials(self.kind,33))
        me.polygons.foreach_set('use_smooth',np.ones(len(me.polygons),dtype=bool))
        u=me.uv_layers.new(name='UVMap')
        u.data.foreach_set('uv',verts[faces.ravel(),6:8].astype('f').ravel())
        attribute(me,'wl_color','FLOAT_COLOR',np.column_stack((np.minimum(verts[:,8:11],1.),np.ones(len(verts)))))
        if self.kind==32:
            # In the old mesh the last float is a pointwise radius. WLM
            # requires flat primitive attributes, so record the face mean.
            channel=me.attributes.new('wl_part','FLOAT','FACE')
            channel.data.foreach_set('value',verts[faces,12].mean(axis=1).astype('f'))
        else:
            if np.ptp(verts[faces,12],axis=1).max():raise ValueError('Mixed foliage masks')
            attribute(me,'wl_part','FLOAT',verts[:,12])
        me.normals_split_custom_set_from_vertices(verts[:,3:6].tolist())
        me.update()
        obj=object_for(me,name,layer,key)
        return len(faces)


def camera(root,tag,delta):
    data=bpy.data.cameras.new(tag)
    data.type='ORTHO';data.ortho_scale=16.8
    obj=bpy.data.objects.new(tag,data);root.objects.link(obj)
    obj.location=Vector((.72,0.,6.21))+Vector(delta)
    obj.rotation_euler=(-Vector(delta)).to_track_quat('-Z','Y').to_euler()
    return obj


def make(opts):
    from atelier import Materials,collection,clear_browser_history
    base=opts.base
    output=opts.output.resolve()
    output.mkdir(parents=True,exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name='临岸双树 · 常绿阔叶'
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1.
    scene['origin']=(-1632.528931,.952028513,-833.079468)
    scene['origin_2']=(-1634.378540,.983605206,-827.729004)
    scene['planting_scales']=(1.285013676,1.223691702)
    scene['notes']='沿用原场景 Camphor 的株形与相位，两株共用母版。实际物种与分枝未经辨认。'
    scene['edit']='展开每档。叶簇由枝尖处的梢基向外生长。保留局部坐标、图集 UV、wl_part 与 wl_color。'
    scene.world=bpy.data.worlds.new('天光')
    scene.world.use_nodes=True
    bg=scene.world.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.61,.74,.81,1.)
    bg.inputs[1].default_value=.67
    rig=collection('镜头与日光')
    sun=bpy.data.lights.new('斜照',type='SUN')
    sun.energy=3.55;sun.angle=.127
    light=bpy.data.objects.new('斜照',sun);rig.objects.link(light)
    light.rotation_euler=(.586,-.76,-.384)
    scene.camera=camera(rig,'隔荷塘',(-18.86,-23.25,-1.8))
    camera(rig,'侧后方',(22.8,19.42,-1.69))
    materials=Materials(base/'leaf.rgba')
    stock=Stock(base,0)
    for lod in range(5):
        key=f'qy-quay-{lod}'
        layer=collection('L%d · 临岸常绿树'%lod)
        layer.hide_render=lod>0
        parts={32:Group(32),33:Group(33),43:Group(43),'shoot':Group(32),'new':Group(33)}
        from canopy import build
        build(stock,base,lod,parts)
        count=0
        for k,label in [(32,'主干与侧枝'),('shoot','短枝与尖梢'),(33,'同位叶簇'),('new','疏展叶簇'),(43,'芽端单叶')]:
            count+=parts[k].finish(f'L{lod} · {label}',layer,key,materials)
        print('QUAY',lod,count)
        if lod>0:
            bpy.context.view_layer.layer_collection.children[layer.name].hide_viewport=True
    scene.render.resolution_x=860;scene.render.resolution_y=860;scene.render.resolution_percentage=100
    scene.render.engine='CYCLES'
    scene.cycles.samples=8;scene.cycles.transparent_max_bounces=42;scene.cycles.use_denoising=True
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active
            v.region_3d.view_location=(.72,0.,6.21)
            v.region_3d.view_distance=15.
            v.region_3d.view_rotation=scene.camera.rotation_euler.to_quaternion()
            v.shading.color_type='MATERIAL';v.shading.show_cavity=True
            v.overlay.show_floor=False;v.overlay.show_extras=False
    clear_browser_history()
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(output/'Quay.blend'),compress=True,relative_remap=False)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('botany',type=Path)
    parser.add_argument('base',type=Path)
    parser.add_argument('output',type=Path)
    opts=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    sys.path.insert(0,str(opts.botany.resolve()))
    make(opts)

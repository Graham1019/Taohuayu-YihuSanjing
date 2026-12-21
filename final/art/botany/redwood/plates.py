"""Build or reproject 16 editable, metre-scale branch ends in Blender."""
import argparse
from pathlib import Path
import struct,sys
import numpy as np,bpy

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent)]
from sprig import draft, RECIPES
from atelier import V, X, Y, Z, unit, collection, attribute, Sheet, node

class Proof:
    """Separate botanical pigment, leaf/wood mask and local warmth."""
    def __init__(self,slot):
        self.slot=slot
        self.surface=Sheet(43,38)
        self.pairs=0
        self.shoots=0

    def bearing(self,line,base,tip,value,heat,rachis):
        if rachis:self.shoots+=1
        radii=[base+(tip-base)*j/(len(line)-1) for j in range(len(line))]
        def color(t,p):
            return V((value*(.846+.143*t),.25 if rachis else 0.,heat))
        self.surface.strand(line,radii,3 if rachis else 5,color)

    def leaf(self,slab,shade,sign,value,heat):
        self.pairs+=1
        points=[]
        for p,lum in zip(slab,(.721,.831,.932,1.114,1.093,1.167,1.21)):
            points.append(self.surface.v(p,(value*lum,1.,heat)))
        for face in [(0,2,3,1),(2,4,5,3),(4,6,5)]:
            self.surface.face(*(points[i] for i in (face if sign>0 else face[::-1])))

    def finish(self,root,material):
        name=f'枝样 {self.slot:02d} · {self.shoots} 羽枝'
        me=bpy.data.meshes.new(name)
        me.from_pydata(self.surface.p,[],self.surface.faces)
        me.update()
        attribute(me,'leaf_ink','FLOAT_COLOR',self.surface.colors)
        me.materials.append(material)
        me.update()
        ob=bpy.data.objects.new(name,me)
        ob.location=(self.slot%4*.613,self.slot//4*.67,0.)
        ob['plate']=self.slot
        ob['needles']=self.pairs
        ob['shoots']=self.shoots
        ob['anchor']='+Y grows away from local origin. Edit in mesh space.'
        root.objects.link(ob)
        print('Plate',self.slot, self.shoots,'shoots',self.pairs,'needles')

def inspection():
    mat=bpy.data.materials.new('羽枝 · 检查墨层')
    mat.use_nodes=True
    nt=mat.node_tree
    attr=node(nt.nodes,'ShaderNodeAttribute','木色及叶色',-788,227)
    attr.attribute_name='leaf_ink'
    split=node(nt.nodes,'ShaderNodeSeparateXYZ','明度与柄',-578,227)
    nt.links.new(attr.outputs['Color'],split.inputs[0])
    mix=node(nt.nodes,'ShaderNodeMixRGB','配色仅供预览',-362,227)
    mix.inputs[1].default_value=(.127,.056,.033,1.)
    mix.inputs[2].default_value=(.584,.228,.063,1.)
    nt.links.new(split.outputs[1],mix.inputs[0])
    scale=node(nt.nodes,'ShaderNodeVectorMath','两侧及尖端明度',-148,215)
    scale.operation='SCALE'
    nt.links.new(split.outputs[0],scale.inputs['Scale'])
    nt.links.new(mix.outputs[0],scale.inputs[0])
    bs=nt.nodes.get('Principled BSDF')
    nt.links.new(scale.outputs[0],bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value=.59
    return mat

def reproject(dest):
    members=sorted([o for o in bpy.context.scene.objects if 'plate' in o],key=lambda o:o['plate'])
    if [o['plate'] for o in members]!=list(range(16)):raise ValueError('Expected plates 0..15')
    with dest.open('xb') as stream:
        stream.write(b'QYP1')
        for ob in members:
            me=ob.data
            me.calc_loop_triangles()
            pos=np.empty((len(me.vertices),3),'f')
            me.vertices.foreach_get('co',pos.ravel())
            dye=np.empty((len(me.vertices),4),'f')
            me.attributes['leaf_ink'].data.foreach_get('color',dye.ravel())
            tris=np.empty((len(me.loop_triangles),3),'i')
            me.loop_triangles.foreach_get('vertices',tris.ravel())
            stream.write(struct.pack('<II',len(pos),len(tris)))
            stream.write(np.column_stack((pos,dye[:,:3])).astype('<f4').tobytes())
            stream.write(tris.astype('<i4').tobytes())

def proof(folder):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.world=bpy.data.worlds.new('自然光')
    s.world.use_nodes=True
    s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.642,.78,.853,1)
    root=collection('03 · 羽枝版样')
    material=inspection()
    for slot in range(len(RECIPES)):
        model=Proof(slot)
        draft(model,slot)
        model.finish(root,material)
    sun=bpy.data.lights.new('光',type='SUN')
    sun.energy=3.6;sun.angle=.185
    o=bpy.data.objects.new('光',sun)
    s.collection.objects.link(o)
    o.rotation_euler=(.333,-.536,-.441)
    cam=bpy.data.cameras.new('羽枝')
    cam.type='ORTHO';cam.ortho_scale=.685
    ob=bpy.data.objects.new('羽枝',cam)
    ob.location=(0.,.219,6.)
    s.collection.objects.link(ob);s.camera=ob
    s.render.resolution_x=1152
    s.render.resolution_y=1220
    s.render.resolution_percentage=100
    s.render.engine='CYCLES'
    s.cycles.samples=8;s.cycles.use_denoising=True
    s['plate_order']='0..15 left to right and bottom to top. Frame the branch with Numpad period.'
    s['bake']='Move vertices in local mesh space. leaf_ink R light, G stem-to-leaf, B seasonal tone.'
    s['taxon']='Metasequoia glyptostroboides. Procedural paired foliage in metres.'
    from mathutils import Quaternion
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_location=(.9195,1.246,0.)
            view.region_3d.view_rotation=Quaternion((1.,0.,0.,0.))
            view.region_3d.view_distance=2.93
            view.region_3d.view_perspective='ORTHO'
            view.shading.color_type='MATERIAL'
            view.shading.show_cavity=True
            view.overlay.show_extras=False
            view.overlay.show_floor=False
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/'Feathers.blend'),compress=True)
    for slot in (0,5,9,11,13):
        cam.ortho_scale=.432 if slot==0 else .105 if slot in (9,11) else .685
        y=.162 if slot==0 else .04 if slot in (9,11) else .252
        ob.location=(.613*(slot%4),y+.67*(slot//4),6.)
        s.render.filepath=str(folder/f'plate-{slot:02d}.png')
        bpy.ops.render.render(write_still=True)

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('--from-master',action='store_true')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    out=args.folder.resolve()
    out.mkdir(exist_ok=True,parents=True)
    if not args.from_master:
        if (out/'Feathers.blend').exists():raise FileExistsError(out)
        proof(out)
    reproject(out/'plates.bin')

if __name__=='__main__':main()

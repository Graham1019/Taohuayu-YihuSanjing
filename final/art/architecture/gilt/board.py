"""Author the editable East plaque, in the original gardenBoard frame in metres.

blender --factory-startup -b -P board.py -- <outline.json> <new-output>
A fresh output directory is required. Runtime and recooks use only the blend.
"""
import math
from pathlib import Path
import json
import sys
import bpy
import bmesh
from mathutils import Vector

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parents[2]/'tools'/'studio'))
import export
import inspect_master

def paint(label,kind,part,hexcode,rough=.39):
    mat=bpy.data.materials.new(label)
    rgb=[v/255. for v in bytes.fromhex(hexcode)]
    mat['wl_srgb']=rgb
    mat['wl_kind']=kind
    mat['wl_part']=part
    mat.diffuse_color=(*[v**2.18 for v in rgb],1.)
    mat.roughness=rough
    mat.metallic=1. if kind in (9,10) else 0.
    mat.use_nodes=True
    surface=mat.node_tree.nodes.get('Principled BSDF')
    surface.inputs['Base Color'].default_value=mat.diffuse_color
    surface.inputs['Metallic'].default_value=mat.metallic
    surface.inputs['Roughness'].default_value=rough
    return mat

def uvmap(mesh):
    # Metric planar faces, including the thin returns under the lettering.
    uv=mesh.uv_layers.new(name='米')
    for f in mesh.polygons:
        n=f.normal
        axis=max(range(3),key=lambda i:abs(n[i]))
        a,b=[(1,2),(0,2),(0,1)][axis]
        if axis!=2 and mesh.name.startswith('吊木'):
            a,b=b,a
        for index in f.loop_indices:
            p=mesh.vertices[mesh.loops[index].vertex_index].co
            uv.data[index].uv=(p[a],p[b])

def part(group,mesh,materials):
    for layer in materials:mesh.materials.append(layer)
    mesh.update()
    uvmap(mesh)
    obj=bpy.data.objects.new(mesh.name,mesh)
    group.objects.link(obj)
    obj['wl_asset']='architecture/qy-board'
    return obj

def block(group,label,centre,bounds,bevel,material):
    b=bmesh.new()
    bmesh.ops.create_cube(b,size=1.)
    for v in b.verts:
        v.co=Vector([centre[i]+bounds[i]*v.co[i] for i in range(3)])
    b.normal_update()
    bmesh.ops.bevel(b,geom=list(b.verts)+list(b.edges),offset=bevel,segments=3,profile=.5,affect='EDGES')
    mesh=bpy.data.meshes.new(label)
    b.normal_update()
    b.to_mesh(mesh)
    b.free()
    return part(group,mesh,[material])

def case(group,field,bed,trim,gilt):
    # Topological contact is also an optical requirement. Retain separate
    # editable characters but share every boundary point with their seats.
    verts=[]
    slots={}
    faces=[]
    coats=[]
    def point(x,z,d):
        key=tuple(round(a,6) for a in (x,-d,z))
        if key not in slots:
            slots[key]=len(verts)
            verts.append(key)
        return slots[key]
    for triangle in field:
        faces.append([point(x,z,.049) for x,z in triangle])
        coats.append(0)
    corners=[(-1,-1),(1,-1),(1,1),(-1,1)]
    rings=[(0.,.049),(.001,.0545),(.003,.0568),(.006,.0575),
           (.013,.0573),(.0162,.056),(.0176,.054),(.0186,.0618),
           (.0208,.0639),(.023,.0645),(.0278,.0645),(.0303,.0656),
           (.0324,.0684),(.034,.0715),(.0367,.0734),(.0397,.0745),
           (.0432,.0741),(.0462,.0728),(.0484,.0705),(.0495,.0678),
           # A carved rebate meeting the shoulder of the black field.
           # The section continues around the lower edge seen from below.
           (.0495,.0605),(.0491,.058),(.0478,.0556),(.0461,.0542),
           (.0446,.0521),(.0442,.0493),(.0445,.0472),(.0457,.0455),
           (.0476,.0441),(.0489,.0424),(.0495,.0405),(.0495,.034),
           (.0491,.0328),(.0482,.0316),(.0474,.0304),(.0471,.0288),
           (.0474,.0273),(.0482,.026),(.0491,.0248),(.0495,.0231),
           (.0495,-.044),(.0487,-.0465),(.0472,-.0481),(.045,-.049)]
    for i,(add,d) in enumerate(rings):
        row=[point(sx*(.8935+add),sz*(.228+add),d) for sx,sz in corners]
        if i:
            for j in range(4):
                l=(j+1)%4
                faces.append((prev[j],row[j],row[l],prev[l]))
                coats.append(2 if i<=6 else 1)
        prev=row
    faces.append(row[::-1])
    coats.append(1)
    mesh=bpy.data.meshes.new('匾身 · 髹漆与阴阳线')
    mesh.from_pydata(verts,[],faces)
    obj=part(group,mesh,[bed,trim,gilt])
    for f,c in zip(mesh.polygons,coats):
        f.material_index=c
    return obj

def check(objects):
    # Every edge of the assembled face, including all counters, has a
    # single return. A ray from the lake never encounters a black cap
    # a few millimetres behind a gold one.
    from collections import Counter
    edges=Counter()
    for obj in objects:
        mesh=obj.data
        points=[tuple(round(x,6) for x in v.co) for v in mesh.vertices]
        for f in mesh.polygons:
            q=[points[i] for i in f.vertices]
            edges.update(zip(q,q[1:]+q[:1]))
    faults=[(a,b) for (a,b),n in edges.items() if n!=1 or edges[b,a]!=1]
    if faults:
        raise ValueError(f'{len(faults)} unpaired edges in the tablet, first {faults[0]}')
    print('Assembly',len(edges)//2,'paired edges',flush=True)

def tack(group,x,z,material):
    p=[]
    faces=[]
    n=36
    section=[(.0043,.0826),(.0047,.0834),(.0047,.0842),(.0046,.0847),
             (.0043,.0852),(.0037,.0858),(.0028,.08615),(.0018,.08635),(.0008,.08642)]
    for i,(r,d) in enumerate(section):
        for j in range(n):
            a=j*math.tau/n
            p.append((x+r*math.cos(a),-d,z+r*math.sin(a)))
            if i:
                v=i*n+j
                w=i*n+(j+1)%n
                faces.append((v-n,w-n,w,v))
    faces.extend([tuple(reversed(range(n))),tuple(range(len(p)-n,len(p)))])
    mesh=bpy.data.meshes.new('扣钉')
    mesh.from_pydata(p,[],faces)
    for f in mesh.polygons:
        f.use_smooth=f.loop_total==4
    return part(group,mesh,[material])

def run(source,dest):
    dest.mkdir(exist_ok=False,parents=True)
    strokes=json.loads(source.read_text(encoding='utf8'))
    assert strokes['cells']=='迎薰閣'
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.name='迎薰閣 · 东檐题名'
    sc.unit_settings.system='METRIC'
    sc['interface']='East door, local X reader right, -Y towards lake, centre height 5.029 m'
    sc['inscription']='迎薰閣'
    sc['order']='right to left'
    sc['credit']='Zhuque Fangsong · 0.212 · SIL OFL 1.1'
    sc['reference']=strokes['source']
    for attr in ('bevel','weight','em','aspect','pitch'):
        sc['type_'+attr]=strokes[attr]
    def group(name):
        g=bpy.data.collections.new(name)
        sc.collection.children.link(g)
        return g
    backing=group('01 · 漆地与挂接')
    rails=group('02 · 阶线')
    text=group('03 · 字口')
    bed=paint('黑漆地',6,528,'2e231e',.297)
    lacquer=paint('髹漆框',6,529,'4b2c1f',.337)
    gilt=paint('泥金线',10,530,'cd9648',.413)
    brass=paint('旧铜挂扣',9,533,'ad7b44',.465)
    timber=paint('挂木',5,503,'573b2b',.481)
    colors=dict(back=bed,side=paint('字侧 · 赭',10,532,'875327',.446),
                bead=paint('棱口 · 贴箔',10,531,'ffd889',.296),
                gold=paint('字面 · 贴箔',10,534,'f8c357',.352))
    assembly=[case(backing,strokes['field'],bed,lacquer,gilt)]
    for side in (-1,1):
        x=side*.329*1.787
        block(backing,'吊木',(x,.079,.199),(.087,.103,.461),.004,timber)
        block(backing,'上枕',(x,.139,.384),(.139,.224,.122),.005,timber)
        block(rails,'铜扣',(x,-.068,.259),(.069,.031,.032),.003,brass)
        for t in (-1.,1.):
            tack(rails,x+t*.021,.259,brass)
    for i,letter in enumerate(strokes['shape']):
        name=letter['letter']
        assert name==strokes['cells'][i] and letter['overlap1000']>.97
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata([(x,-d,z) for x,z,d in letter['points']],[],[r[1:] for r in letter['faces']])
        obj=part(text,mesh,list(colors.values()))
        obj['glyph']=name
        obj['order_from_right']=i+1
        obj['outline_iou_1000']=letter['overlap1000']
        for f,row in zip(mesh.polygons,letter['faces']):
            f.material_index=list(colors).index(row[0])
        # Blend around bends and across the two courses of the rolled rim.
        # Keep a perfectly planar struck face, even at the narrow tips.
        mesh.set_sharp_from_angle(angle=math.radians(46.))
        for f in mesh.polygons:
            f.use_smooth=f.material_index in (1,2)
        mesh.update()
        assembly.append(obj)
    check(assembly)

    sc.world=bpy.data.worlds.new('漫射')
    sc.world.color=(.39,.43,.468)
    sc.render.engine='CYCLES'
    sc.cycles.samples=12
    sc.cycles.max_bounces=2
    sc.cycles.use_denoising=False
    sc.cycles.device='CPU'
    sc.render.resolution_x,sc.render.resolution_y=1710,665
    sc.render.resolution_percentage=100
    sc.render.threads_mode='FIXED'
    sc.render.threads=6
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    cam=bpy.data.cameras.new('匾额')
    camera=bpy.data.objects.new('平视',cam)
    sc.collection.objects.link(camera)
    sc.camera=camera
    camera.location=(0,-2.956,0)
    camera.rotation_euler=(math.pi/2,0,0)
    cam.lens=52.
    lamp=bpy.data.lights.new('侧光','AREA')
    lamp.energy=67
    lamp.shape='RECTANGLE'
    lamp.size=1.8
    lamp.size_y=.86
    key=bpy.data.objects.new('檐外',lamp)
    key.location=(-.67,-.98,.71)
    key.rotation_euler=(-key.location).to_track_quat('-Z','Y').to_euler()
    sc.collection.objects.link(key)
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/'GardenBoard.blend'),compress=True)
    inspect_master.main(dest/'master.json')
    export.main(dest/'wlx')
    for j,view in enumerate(('front','raking')):
        if j:
            camera.location=(.946,-1.184,-.549)
            camera.rotation_euler=(Vector((.113,-.049,0))-camera.location).to_track_quat('-Z','Y').to_euler()
            cam.lens=28.5
        sc.render.filepath=str(dest/(view+'.png'))
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    run(*(Path(a).resolve() for a in sys.argv[sys.argv.index('--')+1:]))

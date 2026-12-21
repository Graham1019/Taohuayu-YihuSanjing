"""Create an editable, surveyed east parapet insert. This authoring step never overwrites an edited master."""
import sys,math
from pathlib import Path
import bpy,bmesh
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'bridges'))
import stone_uv

dst=Path(sys.argv[sys.argv.index('--')+1]).resolve()
if dst.exists():raise FileExistsError(dst)
bpy.ops.wm.read_factory_settings(use_empty=True)
# Use the same reversible post-bevel corner projection as the adjoining
# crest. Do not depend on the bevel modifier's float interpolation order.
projection=stone_uv.new_group()
s=bpy.context.scene;s.name='荷塘东拱 · 顶栏石'
s.unit_settings.system='METRIC'
s.world=bpy.data.worlds.new('天光');s.world.color=(.45,.52,.63)
s['anchor']='lotusFront(0,1.887,-1.18), +X along crest. +Y toward lake.'
s['evidence']='K1A1575 / T02 visible outline. The bevel profile and tenons are inferred.'
def group(name):
    c=bpy.data.collections.new(name);s.collection.children.link(c);return c
body=group('01 · 石栏  槽口与斜肩')
trim=group('02 · 披水压顶与勒脚')
gauge=group('03 · 米尺与轴向  仅供检查')
rig=group('04 · 摄影与日光  不导出')
def finish(name,col,k=4,rough=.77):
    m=bpy.data.materials.new(name)
    c=tuple(v/255 for v in bytes.fromhex(col))
    m.diffuse_color=(*(v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in c),1.)
    m.roughness=rough;m['wl_srgb']=c;m['wl_kind']=k;m['wl_part']=-1.
    return m
granite=finish('青灰石 · 细錾面','83847b')
lip=finish('浅灰 · 清水磨','97998e',rough=.48)
toe=finish('背阴积渍','696e63')
throat=finish('内膛 · 斧凿面','77786b')
def mesh(name,verts,faces,col,mat,bevel,other=None,ids=()):
    me=bpy.data.meshes.new(name);me.from_pydata(verts,[],faces);me.update()
    me.materials.append(mat)
    if other:
        me.materials.append(other)
        for i in ids:me.polygons[i].material_index=1
    bm=bmesh.new();bm.from_mesh(me)
    assert all(e.is_manifold for e in bm.edges)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    assert bm.calc_volume(signed=True)>0
    uv=bm.loops.layers.uv.new(stone_uv.MAP)
    for f in bm.faces:
        axis=max(range(3),key=lambda j:abs(f.normal[j]))
        for l in f.loops:
            x,y,z=l.vert.co
            l[uv].uv=[(y,z),(x,z),(x,y)][axis]
    bm.to_mesh(me);bm.free();me.update()
    ob=bpy.data.objects.new(name,me);col.objects.link(ob)
    ob['wl_asset']='panel/lotus-crest'
    beveler=ob.modifiers.new('原石倒棱 · 可调','BEVEL')
    beveler.width=bevel;beveler.segments=3;beveler.limit_method='ANGLE'
    beveler.angle_limit=math.radians(23);beveler.harden_normals=True
    wn=ob.modifiers.new('磨平大面','WEIGHTED_NORMAL');wn.keep_sharp=True
    ob.modifiers.new(stone_uv.LABEL,'NODES').node_group=projection
    return ob

# Eight-sided loops with a real through mortise and two asymmetric return shoulders.
outside=[(-.644,.078),(.644,.078),(.657,.091),(.657,.449),(.638,.468),(-.638,.468),(-.657,.449),(-.657,.091)]
inside=[(-.557,.126),(.548,.126),(.588,.146),(.588,.193),(.553,.212),(-.551,.212),(-.589,.191),(-.589,.147)]
verts=[(x,y,z) for y in (-.068,.068) for loop in (outside,inside) for x,z in loop]
faces=[]
for j in range(8):
    k=(j+1)%8
    faces += [(j,k,8+k,8+j),(16+j,24+j,24+k,16+k),(j,k,16+k,16+j),(8+j,24+j,24+k,8+k)]
slab=mesh('栏心 · 一字长透孔',verts,faces,body,granite,.0062,throat,range(3,32,4))
def course(name,outline,span,material,width):
    v=[(x,y,z) for x in (-span/2,span/2) for y,z in outline]
    n=len(outline)
    f=[list(range(n)),list(range(n,2*n))]+[(j,j+n,(j+1)%n+n,(j+1)%n) for j in range(n)]
    return mesh(name,v,f,trim,material,width)
course('压顶 · 双坡滴水',[(-.069,.464),(-.084,.476),(-.084,.506),(-.076,.515),(-.011,.525),(.021,.525),(.077,.515),(.084,.504),(.084,.478),(.070,.464)],1.319,lip,.0039)
course('足线 · 收入柱间',[(-.094,.071),(-.094,.086),(-.079,.104),(.079,.104),(.094,.086),(.094,.071)],1.32,toe,.0028)
course('通长下唇',[(-.072,.222),(-.075,.233),(-.069,.244),(-.061,.244),(-.061,.222)],1.31,throat,.0018)
# Construction guides excluded from both runtime payload and the GLB selection.
for a,p in [('O',(0,0,0)),('E · X',(.5,0,0)),('N · Y',(0,.5,0)),('Z · 上',(0,0,.5))]:
    o=bpy.data.objects.new(a,None);gauge.objects.link(o);o.location=p;o.empty_display_type='ARROWS';o.empty_display_size=.08
m=bpy.data.meshes.new('尺 · 1 m')
v=[];edges=[]
for i in range(11):
    v.extend([(-.5+i*.1,0,.011),(-.5+i*.1,0,.011+(.029 if i%5==0 else .016))])
    edges.append((2*i,2*i+1))
    if i:edges.append((2*i-2,2*i))
m.from_pydata(v,edges,[]);o=bpy.data.objects.new('1 m · 每格 100 mm',m);gauge.objects.link(o);o.hide_render=True
for tag,loc in [('前面',(.08,2.15,.42)),('反面',(-.7,-2.15,.39)),('压顶',(.71,1.28,1.66)),('内膛',(1.1,1.76,.075))]:
    c=bpy.data.cameras.new(tag);cam=bpy.data.objects.new(tag,c);rig.objects.link(cam)
    cam.location=loc;cam.rotation_euler=(Vector((0,0,.28))-cam.location).to_track_quat('-Z','Y').to_euler()
    c.lens=48
    if tag=='前面':s.camera=cam
d=bpy.data.lights.new('漫射','AREA');d.energy=85;d.size=1.7
lamp=bpy.data.objects.new('侧光',d);rig.objects.link(lamp);lamp.location=(1.4,1.7,1.96)
lamp.rotation_euler=(-lamp.location).to_track_quat('-Z','Y').to_euler()
s.render.engine='CYCLES';s.cycles.samples=16;s.render.resolution_x=1200;s.render.resolution_y=600
s.render.resolution_percentage=100
bpy.context.view_layer.objects.active=slab
for o in (*body.objects,*trim.objects):o.select_set(True)
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        sp=area.spaces.active;sp.region_3d.view_distance=1.87;sp.region_3d.view_location=(0,0,.26)
        sp.region_3d.view_rotation=(Vector((0,0,.28))-Vector((1.2,2.,.86))).to_track_quat('-Z','Y')
        sp.shading.color_type='MATERIAL';sp.shading.show_cavity=True;sp.overlay.show_extras=False
dst.parent.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(dst),compress=True)

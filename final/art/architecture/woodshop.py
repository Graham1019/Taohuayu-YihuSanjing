"""Profile, mortise, sweep and tile tools for locally oriented WL1 buildings.

Uses only Blender's bundled modules. A Stock is one editable object, not one
draw call. Its local grain direction is measured in metres in the U channel.
"""
from __future__ import annotations

from math import cos, sin, tau, radians
from dataclasses import dataclass
from pathlib import Path
from itertools import accumulate
from array import array

import bpy
from mathutils import Vector as V

X, Y, Z = V((1,0,0)), V((0,1,0)), V((0,0,1))
AXES = (X, Y, Z)
PAVING, STONE, WOOD, LACQUER, TILE, LIME, BRONZE, GILT, WINDOW, LANTERN, CLAY = range(3,14)


def linear(s):
    return s/12.92 if s <= .04045 else ((s+.055)/1.055)**2.4


@dataclass(frozen=True)
class Finish:
    name: str
    colour: int
    kind: int
    roughness: float = .55
    part: float = -1.
    painted: bool = False

    def material(self):
        if self.name in bpy.data.materials:
            return bpy.data.materials[self.name]
        mat = bpy.data.materials.new(self.name)
        srgb = [((self.colour>>i) & 255)/255 for i in (16,8,0)]
        mat["wl_srgb"] = srgb
        mat["wl_kind"] = int(self.kind)
        mat["wl_part"] = float(self.part)
        mat.diffuse_color = tuple(map(linear,srgb))+(1.,)
        mat.metallic = .73 if self.kind in (BRONZE,GILT) else 0.
        mat.roughness = self.roughness
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = mat.diffuse_color
        bsdf.inputs["Metallic"].default_value = mat.metallic
        bsdf.inputs["Roughness"].default_value = self.roughness
        if self.painted:
            # Per-vertex mineral and moss colour is a surface treatment,
            # never a painted shadow. Show the same modulation in Blender.
            attr=mat.node_tree.nodes.new('ShaderNodeVertexColor')
            attr.layer_name='wl_color'
            attr.location=(-630,245)
            mix=mat.node_tree.nodes.new('ShaderNodeMixRGB')
            mix.blend_type='MULTIPLY'
            mix.inputs[0].default_value=1.
            mix.inputs[1].default_value=mat.diffuse_color
            mix.location=(-315,257)
            mat.node_tree.links.new(attr.outputs['Color'],mix.inputs[2])
            mat.node_tree.links.new(mix.outputs['Color'],bsdf.inputs['Base Color'])
        return mat


# The exposed surfaces are slightly chalked and warm. End grain and recessed
# members use separate samples. The textures themselves are tiled by West.
FIR = Finish("Fir | 杉木柱",0x92614A,WOOD)
CINNABAR = Finish("Red wash | 红棕罩漆",0x88422E,LACQUER,.43)
CHERRY = Finish("Red lead | 朱色椽端",0xA84C30,LACQUER,.43)
ELM = Finish("Elm | 榆木",0x9D7050,WOOD)
OAK = Finish("Oak | 深色枋",0x694533,WOOD)
EDGE = Finish("Edge | 磨光阳角",0xB28258,WOOD,.48)
RAIL = Finish("Rail | 旧楠木",0x785339,WOOD,.53)
WALNUT = Finish("Walnut | 里侧板",0x624437,WOOD,.58)
SHADE = Finish("Chestnut | 格心",0x553929,WOOD)
SILL = Finish("Ebonised | 墨色槛",0x393330,WOOD,.47)
GOLD = Finish("Gilt | 旧金",0xB5955C,GILT,.4)
BRASS = Finish("Fittings | 旧铜",0x85734C,BRONZE,.5)
IRON = Finish("Forged | 铁件",0x4A453B,BRONZE,.59)
LIMEWASH = Finish("Lime | 粉墙",0xDCD7C7,LIME,.81)
WARMWHITE = Finish("Warm lime | 泛黄灰泥",0xC8C0A9,LIME,.83)
CHALK = Finish("Pale stone | 白石",0xD2CEC0,STONE,.77)
PIER = Finish("Foundation | 承台麻石",0xB7B5A8,STONE,.72)
PIER_LOWER = Finish("Stone foot | 下碇",0xB7B6A5,STONE,.79,60.,True)
SPLASH = Finish("Lime splash | 潮痕灰浆",0xDBD7C7,LIME,.82,-1.,True)
DAMP = Finish("Granite splash | 潮痕麻石",0xBCBBAE,STONE,.74,-1.,True)
SHADELIGHT = Finish("Warm linen | 绢罩内光",0xFFCC87,LANTERN,.67)
PAVERS = tuple(Finish(f"Granite {i+1} | 板石",v,STONE,.78)
               for i,v in enumerate((0x9B9C93,0xA3A295,0x999790,0x94928D,0xA3A195,0x9B9A8C)))
PLATES = tuple(Finish(f"Tile {i+1} | 覆瓦",v,TILE,.56)
               for i,v in enumerate((0x5B5E5C,0x636560,0x676961,0x686860,0x62635F,0x575956)))
TILE_FACE = Finish("Closed end | 瓦当",0x555955,TILE,.57)
TILE_LIP = Finish("Clay edge | 烧结瓦唇",0x777872,TILE,.61)
RIDGE = Finish("Ash ridge | 灰脊",0x73726A,TILE,.67)
RIDGE_SEAM = Finish("Clay joint | 接灰",0x585950,TILE,.71)
CHISEL = Finish("End grain | 断面",0x98402B,LACQUER,.63)
PAN = Finish("Pan | 底瓦",0x474C4D,TILE,.71)
FLASH = Finish("Flashing | 屋根泛水",0x8B8978,STONE,.7)
FINIAL = Finish("Terracotta | 陶宝顶",0xB86645,CLAY,.58)
FOOT = Finish("Red clay | 束腰",0x9A452E,CLAY,.57)


def vector(p):
    return p if isinstance(p,V) else V(p)


def dist(values):
    yield 0.
    yield from accumulate((a-b).length for a,b in zip(values,values[1:]))


def profile(w,h,b=0.):
    """Octagon with four narrow pinched edges, or a plain mortised post."""
    a,d=w*.5,h*.5
    if b<=0:
        return [(-a,-d),(a,-d),(a,d),(-a,d)]
    b=min(b,.38*w,.38*h)
    return [(-a+b,-d),(a-b,-d),(a,-d+b),(a,d-b),
            (a-b,d),(-a+b,d),(-a,d-b),(-a,-d+b)]


def direction(start,end,across=None):
    u=(end-start).normalized()
    if across is None:
        v = (Z if abs(u.z)<.98 else Y).cross(u).normalized()
    else:
        ref=vector(across)
        v=(ref-u*ref.dot(u)).normalized()
    w=u.cross(v)
    if w.length<.98: raise ValueError("Degenerate beam axis")
    return u,v,w


class Stock:
    def __init__(self):
        self.vertices=[]
        self.polygons=[]
        self.uv=array('f')
        self.indices=array('i')
        self.smooth=array('b')
        self.slots={}
        self.tints={}

    def ring(self,points):
        start=len(self.vertices)
        self.vertices.extend(points)
        return list(range(start,len(self.vertices)))

    def face(self,indices,uv,paint,soft=False):
        self.polygons.append(indices)
        self.uv.extend(c for pair in uv for c in pair)
        self.indices.append(self.slots.setdefault(paint,len(self.slots)))
        self.smooth.append(1 if soft else 0)

    def patch(self,rows,paint,*,soft=False,flip=False,uv=None,faces=None):
        """Grid normal follows across × down the rows. Tile U follows slope."""
        prev=None
        if uv is None:
            us=list(dist([r[len(r)//2] for r in rows]))
            uv=[[(u,v) for v in dist(row)] for row,u in zip(rows,us)]
        for i,row in enumerate(rows):
            ids=self.ring(row)
            if prev:
                for j in range(len(ids)-1):
                    q=(prev[j],prev[j+1],ids[j+1],ids[j])
                    st=(uv[i-1][j],uv[i-1][j+1],uv[i][j+1],uv[i][j])
                    self.face(q[::-1] if flip else q,st[::-1] if flip else st,faces[i-1] if faces else paint,soft)
            prev=ids

    def sweep(self,rings,paint,*,soft=False,caps=3,cap_paint=None,tex=(0,0),
              lengths=None,closed=True):
        """Loft compatible sections CCW around the section travel direction."""
        if lengths is None:
            centres=[sum(row,V())/len(row) for row in rings]
            lengths=list(dist(centres))
        n=len(rings[0])
        prev=None
        v0=tex[1]
        for i,row in enumerate(rings):
            if n!=len(row): raise ValueError("Mismatched sweep rings")
            ids=self.ring(row)
            if prev:
                u=tex[0]+lengths[i-1]
                t=tex[0]+lengths[i]
                v=v0
                for j in range(n if closed else n-1):
                    k=(j+1)%n
                    edge=(row[k]-row[j]).length
                    self.face((prev[j],prev[k],ids[k],ids[j]),
                              ((u,v),(u,v+edge),(t,v+edge),(t,v)),paint,soft)
                    v+=edge
            if closed and ((i==0 and caps&1) or (i+1==len(rings) and caps&2)):
                x=(row[1]-row[0]).normalized()
                normal=sum(((p-row[0]).cross(q-row[0]) for p,q in zip(row,row[1:])),V()).normalized()
                y=normal.cross(x)
                seq=ids[::-1] if i==0 else ids
                st=[((self.vertices[j]-row[0]).dot(x),(self.vertices[j]-row[0]).dot(y)) for j in seq]
                self.face(tuple(seq),st,cap_paint or paint)
            prev=ids

    def beam(self,start,end,width,height,paint,*,edge=0.,across=None,caps=3,tex=(0.,0.),endgrain=None):
        p,q=vector(start),vector(end)
        _,v,w=direction(p,q,across)
        shape=[v*x+w*y for x,y in profile(width,height,edge)]
        self.sweep([[a+b for b in shape] for a in (p,q)],paint,caps=caps,cap_paint=endgrain,tex=tex)

    def block(self,center,size,paint,*,edge=0.,axis=None,caps=3,tex=(0.,0.)):
        c=vector(center)
        if axis is None:
            axis=max(range(3),key=lambda i:size[i])
        t=AXES[axis]*(size[axis]*.5)
        self.beam(c-t,c+t,size[(axis+1)%3],size[(axis+2)%3],paint,edge=edge,
                  across=AXES[(axis+1)%3],caps=caps,tex=tex)

    def spindle(self,base,profile,paint,*,axis=Z,count=16,caps=3,angle=0.,tex=(0.,0.),endgrain=None):
        c=vector(base)
        u,v,w=direction(c,c+vector(axis))
        radials=[v*cos(angle+j*tau/count)+w*sin(angle+j*tau/count) for j in range(count)]
        rings=[[c+u*h+side*r for side in radials] for h,r in profile]
        self.sweep(rings,paint,soft=True,caps=caps,cap_paint=endgrain,tex=tex,
                   lengths=list(dist([V((h,r)) for h,r in profile])))

    def pipe(self,start,end,r,paint,*,count=10,caps=3,endgrain=None):
        axis=vector(end)-vector(start)
        self.spindle(start,[(0,r),(axis.length,r)],paint,axis=axis,count=count,caps=caps,endgrain=endgrain)

    def carved(self,outline,across,thickness,paint,*,caps=3):
        """Extrude a shaped board (e.g. scalloped or stepped corbel)."""
        v=vector(across).normalized()*(.5*thickness)
        area=sum(((p-outline[0]).cross(q-outline[0]) for p,q in zip(outline,outline[1:])),V())
        if area.dot(v)<0: outline=outline[::-1]
        self.sweep([[point+a for point in outline] for a in (-v,v)],paint,caps=caps)

    def build(self,name,layer,collection,*,base=V(),bevel=0.,angle=42.):
        mesh=bpy.data.meshes.new(name)
        base=vector(base)
        mesh.from_pydata([p-base for p in self.vertices],[],self.polygons)
        for finish in self.slots:
            mesh.materials.append(finish.material())
        mesh.polygons.foreach_set('material_index',self.indices)
        mesh.polygons.foreach_set('use_smooth',self.smooth)
        if self.tints:
            colour=mesh.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
            rgba=array('f')
            for i in range(len(self.vertices)):
                rgba.extend(self.tints.get(i,(1.,1.,1.)))
                rgba.append(1.)
            colour.data.foreach_set('color',rgba)
        uv=mesh.uv_layers.new(name="Grain · 1m")
        uv.data.foreach_set("uv",self.uv)
        if any(self.smooth):
            mesh.set_sharp_from_angle(angle=radians(angle))
        mesh.update()
        obj=bpy.data.objects.new(name,mesh)
        obj.location=base
        if layer:
            obj["wl_asset"]="architecture/"+layer
        collection.objects.link(obj)
        if bevel:
            mod=obj.modifiers.new("边缘倒角 | eased edges",'BEVEL')
            mod.width=bevel
            mod.segments=2
            mod.limit_method='ANGLE'
            mod.angle_limit=radians(angle)
            mod.harden_normals=True
            normal=obj.modifiers.new("面法线 | weighted planes",'WEIGHTED_NORMAL')
            normal.keep_sharp=True
        return obj


def repeat(obj,spacing,count):
    """Realized only in the evaluated copy. The pitch and count stay editable."""
    ng=bpy.data.node_groups.new(obj.name+" · 复用",'GeometryNodeTree')
    ng.interface.new_socket(name='Geometry',in_out='INPUT',socket_type='NodeSocketGeometry')
    ng.interface.new_socket(name='Geometry',in_out='OUTPUT',socket_type='NodeSocketGeometry')
    def node(kind,x,y):
        n=ng.nodes.new(kind)
        n.location=(x,y)
        return n
    source=node('NodeGroupInput',-550,-120)
    line=node('GeometryNodeMeshLine',-565,120)
    line.mode='OFFSET'
    line.inputs['Count'].default_value=count
    line.inputs['Offset'].default_value=spacing
    scatter=node('GeometryNodeInstanceOnPoints',-295,120)
    realize=node('GeometryNodeRealizeInstances',-50,120)
    result=node('NodeGroupOutput',195,120)
    for a,b in ((source.outputs['Geometry'],scatter.inputs['Instance']),
                (line.outputs['Mesh'],scatter.inputs['Points']),
                (scatter.outputs['Instances'],realize.inputs['Geometry']),
                (realize.outputs['Geometry'],result.inputs['Geometry'])):
        ng.links.new(a,b)
    mod=obj.modifiers.new("间距与重复数 | module spacing",'NODES')
    mod.node_group=ng


def group(title,parent=None):
    c=bpy.data.collections.new(title)
    (parent or bpy.context.scene.collection).children.link(c)
    return c


def link_copy(ob,name,collection,transform):
    obj=ob.copy()
    obj.name=name
    collection.objects.link(obj)
    obj.matrix_world=transform @ ob.matrix_world
    return obj


def new_file(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name=name
    scene.unit_settings.system='METRIC'
    scene.unit_settings.length_unit='METERS'
    scene.unit_settings.scale_length=1.
    scene.render.engine='CYCLES'
    scene.cycles.samples=12
    scene.cycles.max_bounces=4
    scene.world=bpy.data.worlds.new("Soft north light | 天光")
    scene.world.color=(.51,.58,.69)
    scene.view_settings.view_transform='AgX'
    scene.render.resolution_x=1600
    scene.render.resolution_y=1000
    scene.render.resolution_percentage=100
    return scene


def daylight(collection,direction=(.48,-.81,.71)):
    data=bpy.data.lights.new("校核日光","SUN")
    data.energy=3.1
    data.color=(1.,.91,.76)
    data.angle=radians(3.7)
    obj=bpy.data.objects.new(data.name,data)
    collection.objects.link(obj)
    obj.rotation_euler=(-V(direction)).to_track_quat('-Z','Y').to_euler()
    return obj


def camera(collection,name,eye,look,lens=42.,sensor_width=36):
    data=bpy.data.cameras.new(name)
    data.sensor_fit="HORIZONTAL"
    data.sensor_width=sensor_width
    data.lens=lens
    data.display_size=.28
    data.clip_start=.035
    data.clip_end=2000.
    obj=bpy.data.objects.new(name,data)
    collection.objects.link(obj)
    obj.location=eye
    obj.rotation_euler=(vector(look)-vector(eye)).to_track_quat('-Z','Y').to_euler()
    return obj


def save_file(path,eye=(11,-15,9),look=(0,0,4),lens=39.):
    out=Path(path).resolve()
    if out.exists():
        raise FileExistsError(f"Manual edits protected. Choose an empty output path: {out}")
    out.parent.mkdir(parents=True,exist_ok=True)
    b=bpy.context.scene
    rig=group("99 · 校核灯与相机 | Studio")
    daylight(rig)
    b.camera=camera(rig,'Inspect',eye,look,lens=lens)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type!='VIEW_3D':continue
            space=area.spaces.active
            space.overlay.show_extras=False
            space.overlay.show_floor=False
            space.overlay.show_axis_x=False
            space.overlay.show_axis_y=False
            space.shading.color_type='MATERIAL'
            space.shading.show_cavity=True
            region=space.region_3d
            region.view_location=look
            region.view_distance=(V(eye)-V(look)).length*.82
            region.view_rotation=(V(eye)-V(look)).to_track_quat('Z','Y')
            region.view_perspective='PERSP'
    bpy.context.view_layer.update()
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)


class Joinery:
    """Local object groups kept separately editable at every residency level."""

    def __init__(self, key, title):
        self.key=key
        self.root=group('00 · '+title)
        self.pivot=bpy.data.objects.new(title,None)
        self.pivot.empty_display_type='PLAIN_AXES'
        self.pivot.empty_display_size=.46
        self.root.objects.link(self.pivot)
        self.layers={k:group(name) for k,name in (
            ('s','10 · 轮廓及主体 | Structure'),
            ('m','20 · 围护与承托 | Carpentry'),
            ('d','30 · 小木作与瓦面 | Joinery'),
            ('f','40 · 细部与收头 | Finish'))}
        self.proxy=group('80 · 步行碰撞及遮雨 | Proxies')
        self.proxy.hide_render=True
        self.proxy.hide_viewport=True
        self.gauge=group('90 · 交互定位 | Interfaces')
        self.gauge.hide_render=True
        self.gauge.hide_viewport=True
        self.parts={}

    def mount(self,obj):
        obj.parent=self.pivot
        return obj

    def part(self,name):
        obj=self.parts.get(name)
        if obj is None:
            obj=Piece(self,name)
            self.parts[name]=obj
        return obj

    def put(self,stock,title,key,base=None,**kwargs):
        if base is None:
            base=V([(min(p[i] for p in stock.vertices)+max(p[i] for p in stock.vertices))*.5 for i in range(3)])
        name=title+" · "+key.upper()
        return self.mount(stock.build(name,self.key+'-'+key,self.layers[key],base=base,**kwargs))

    def mark(self,name,position,collection=None):
        obj=bpy.data.objects.new(name,None)
        obj.location=vector(position)
        obj.empty_display_size=.15
        obj.empty_display_type='CUBE'
        (collection or self.gauge).objects.link(obj)
        return self.mount(obj)

    def finish(self):
        for part in self.parts.values():
            part.finish()
        bpy.context.view_layer.update()


class Piece:
    def __init__(self,asset,title):
        self.asset,self.title=asset,title
        self.s,self.m,self.d,self.f=Stock(),Stock(),Stock(),Stock()
        self.objects={}

    def finish(self):
        for key in 'smdf':
            stock=getattr(self,key)
            if stock.polygons and key not in self.objects:
                self.objects[key]=self.asset.put(stock,self.title,key)
        return self.objects


@dataclass(frozen=True)
class Bay:
    """When viewed from outside, x increases rightwards and y faces you."""
    c: V
    u: V

    @property
    def n(self):
        return self.u.cross(Z)

    def __call__(self,x=0.,y=0.,z=0.):
        return self.c+self.u*x+self.n*y+Z*z

    def move(self,x=0.,y=0.,z=0.):
        return Bay(self(x,y,z),self.u)

    def angle(self,theta):
        return Bay(self.c,self.u*cos(theta)+self.n*sin(theta))

    def bar(self,stock,x,y,z,length,depth,height,finish,*,direction=0,**options):
        c=self(x,y,z)
        axes=(self.u,-self.n,Z)
        dims=(length,depth,height)
        d=1+direction
        delta=axes[direction]*(dims[direction]*.5)
        stock.beam(c-delta,c+delta,dims[d%3],dims[(d+1)%3],finish,across=axes[d%3],**options)


FACADES=(('南',X),('东',Y),('北',-X),('西',-Y))


def bowed(stock,path,width,height,paint,side,bevel=0.,caps=3,soft=True):
    """Parallel sections on a bent timber. Side is transverse to travel."""
    v=vector(side).normalized()
    rings=[]
    for i,p in enumerate(path):
        t=(path[min(len(path)-1,i+1)]-path[max(0,i-1)]).normalized()
        up=t.cross(v).normalized()
        if up.length<.98: raise ValueError('Bad sweep orientation')
        rings.append([p+v*x+up*y for x,y in profile(width,height,bevel)])
    stock.sweep(rings,paint,caps=caps,soft=soft)

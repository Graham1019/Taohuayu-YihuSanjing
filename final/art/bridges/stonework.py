"""Blender stone workshop. Construction coordinates are (longitudinal, up, across).

The saved geometry is in Blender's right-handed local frame X, -Z, Y. The world
survey transform is recorded on an empty, not baked into any vertex or UV.
"""
from pathlib import Path
import math
import sys
import bpy
import bmesh
from mathutils import Vector


def projected(p):
    x, y, z = p
    return Vector((x, -z, y))


def runtime(p):
    return p[0], p[2], -p[1]


def srgb(c):
    return tuple(b/255 for b in bytes.fromhex(c))


def linear(rgb):
    return tuple(x/12.92 if x <= .04045 else ((x+.055)/1.055)**2.4 for x in rgb)


def finish(name, color, rough=.74, kind=4, part=-1):
    """Metre-scale pores are a Blender preview. wl_color goes to the runtime."""
    mat = bpy.data.materials.new(name)
    rgb = srgb(color)
    mat.diffuse_color = (*linear(rgb), 1.)
    mat.roughness = rough
    mat['wl_kind'], mat['wl_part'], mat['wl_srgb'] = kind, part, rgb
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    new, link = tree.nodes.new, tree.links.new
    p = tree.nodes.get('Principled BSDF')
    p.inputs['Roughness'].default_value = rough
    tint = new('ShaderNodeVertexColor')
    tint.layer_name = 'wl_color'
    tint.location = -730, 340
    tint.label = '錾痕、色根和水线'
    mix = new('ShaderNodeMixRGB')
    mix.blend_type = 'MULTIPLY'
    mix.location = -410, 370
    mix.inputs[0].default_value = 1.
    mix.inputs[1].default_value = mat.diffuse_color
    link(tint.outputs['Color'], mix.inputs[2])
    link(mix.outputs[0], p.inputs['Base Color'])
    coord = new('ShaderNodeTexCoord')
    coord.location = -1000, -55
    grain = new('ShaderNodeTexNoise')
    grain.location = -705, -55
    grain.inputs['Scale'].default_value = 134.0
    grain.inputs['Detail'].default_value = 2.4
    bump = new('ShaderNodeBump')
    bump.location = -370, -90
    bump.inputs['Strength'].default_value = .29
    bump.inputs['Distance'].default_value = .0016
    link(coord.outputs['Object'], grain.inputs['Vector'])
    link(grain.outputs['Fac'], bump.inputs['Height'])
    link(bump.outputs['Normal'], p.inputs['Normal'])
    return mat


def startup(name, anchor, direction):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.name = name
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1
    scene.unit_settings.length_unit = 'METERS'
    scene.world = bpy.data.worlds.new('西湖 · 天光')
    scene.world.color = (.53, .61, .75)
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 12
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.resolution_percentage = 100
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 900
    scene['origin_xyz_m'] = anchor
    scene['axis_xz'] = direction
    scene['units'] = 'm / local Blender (X, Y, Z) = (longitudinal, -across, up)'
    return scene


def group(parent, title, color=None):
    col = bpy.data.collections.new(title)
    parent.children.link(col)
    if color is not None:
        col.color_tag = 'COLOR_%02d' % color
    return col


def empty(col, title, loc=(0.,0.,0.), size=.3):
    o = bpy.data.objects.new(title, None)
    col.objects.link(o)
    o.location = projected(loc)
    o.empty_display_type = 'ARROWS'
    o.empty_display_size = size
    return o


def camera(col, label, eye, aim, vfov=42, size=(1440,900)):
    data = bpy.data.cameras.new(label)
    data.sensor_fit = 'HORIZONTAL'
    data.sensor_width = 36.
    data.lens = 18. * size[1] / size[0] / math.tan(math.radians(vfov)/2)
    data.clip_start = .015 if (projected(aim)-projected(eye)).length < 25 else .35
    data.clip_end = 850
    obj = bpy.data.objects.new(label, data)
    col.objects.link(obj)
    obj.location = projected(eye)
    obj.rotation_euler = (projected(aim)-obj.location).to_track_quat('-Z','Y').to_euler()
    obj['image_px'] = size
    obj['projection'] = 'HORIZONTAL · 36 mm · square pixels · no lens shift or distortion'
    return obj


def sunlight(col, direction, energy=3.5):
    data = bpy.data.lights.new('冬日斜阳', 'SUN')
    data.angle = math.radians(1.6)
    data.energy = energy
    data.color = 1., .849, .704
    obj = bpy.data.objects.new(data.name, data)
    col.objects.link(obj)
    obj.location = projected(direction)
    obj.rotation_euler = (-obj.location).to_track_quat('-Z','Y').to_euler()
    return obj


def save(path, aim, distance, eye=(3,2,-4)):
    from stone_uv import update
    update(bpy.context.scene.objects)
    for area in bpy.context.screen.areas:
        if area.type != 'VIEW_3D':
            continue
        sp = area.spaces.active
        sp.region_3d.view_distance = distance
        sp.region_3d.view_location = projected(aim)
        sp.region_3d.view_rotation = (-projected(eye)).to_track_quat('-Z', 'Y')
        sp.shading.color_type = 'MATERIAL'
        sp.shading.show_cavity = True
        sp.overlay.show_extras = False
        sp.overlay.show_floor = False
        sp.overlay.show_axis_x = False
        sp.overlay.show_axis_y = False
        sp.clip_start = .01
        sp.clip_end = 950
    path.parent.mkdir(parents=True,exist_ok=True)
    if path.exists():
        raise FileExistsError('Choose a new path to preserve local sculpt work: ' + str(path))
    # Background tools only write the requested project, not a separate
    # thumbnail in the user's home directory.
    if bpy.app.background:
        bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(path), compress=True)


def destination():
    path = Path(sys.argv[sys.argv.index('--')+1]).resolve()
    if path.suffix != '.blend' or path.exists():
        raise ValueError('Supply a new .blend path; export edited masters using tools/studio/export.py')
    return path


def bevel(obj, width, segments=2, angle=26):
    if not width:
        return
    m = obj.modifiers.new('錾角 · 毫米', 'BEVEL')
    m.width = width
    m.segments = segments
    m.limit_method = 'ANGLE'
    m.angle_limit = math.radians(angle)
    m.harden_normals = True
    m.use_clamp_overlap = True
    w = obj.modifiers.new('保留石面', 'WEIGHTED_NORMAL')
    w.keep_sharp = True


def metric(p, normal):
    # Dominant-plane projection for dressed stone. Keep the top continuous
    # across adjoining steps; the snow/track shader consumes both coordinates.
    x, y, z = p
    axis = max(range(3), key=lambda i: abs(normal[i]))
    return ((z,y), (x,z), (x,y))[axis]


def shade(value):
    if isinstance(value, (int, float)):
        return (value, value, value)
    return value


class Shell:
    """One or more closed editable shells, with per-loop UVs and brushed colours."""

    def __init__(self):
        self.v = []
        self.f = []
        self.col = []
        self.uv = []
        self.mat = []
        self.soft = set()

    def line(self, points, tint=1.):
        i = len(self.v)
        for p in points:
            self.v.append(tuple(p))
            self.col.append(shade(tint(p) if callable(tint) else tint))
        return list(range(i, len(self.v)))

    def face(self, ids, mat, uv=None, soft=False):
        if soft:
            self.soft.add(len(self.f))
        self.f.append(tuple(ids))
        self.mat.append(mat)
        self.uv.append(dict(zip(ids, uv)) if uv is not None else None)

    def stitch(self, a, b, mat, soft=False, close=True):
        assert len(a) == len(b)
        for j in range(len(a) if close else len(a)-1):
            k = (j+1) % len(a)
            m = mat[j] if isinstance(mat, list) else mat
            self.face([a[j], a[k], b[k], b[j]], m, soft=soft)

    def loft(self, profiles, mat, tint=1., ends=None, soft=False):
        rings = [self.line(profile, tint) for profile in profiles]
        if ends is None:
            ends = mat[0] if isinstance(mat, list) else mat
        self.face(rings[0][::-1], ends)
        for a, b in zip(rings, rings[1:]):
            self.stitch(a, b, mat, soft)
        self.face(rings[-1], ends)
        return rings

    def course(self, x0, x1, y0, y1, z, section, mat, tint=1.):
        """section = [(delta across, delta height), ...], swept between two stations."""
        return self.loft([[(x, y+dh, z+dz) for dz,dh in section]
                          for x,y in ((x0,y0), (x1,y1))], mat, tint)

    def block(self, x0, x1, y0, y1, z0, z1, mat, tint=1.):
        return self.course(x0, x1, 0., 0., 0., [(z0,y0),(z1,y0),(z1,y1),(z0,y1)], mat, tint)

    def extrude(self, outline, z0, z1, mat, tint=1., ends=None):
        return self.loft([[(x,y,z) for x,y in outline] for z in (z0,z1)], mat, tint, ends)

    def shaft(self, x, z, profiles, mat, tint=1., corner=.008):
        rings = []
        for y, width, depth in profiles:
            a,b=width/2,depth/2
            c=min(a*.38,b*.38,corner)
            ring = [(-a+c,-b),(a-c,-b),(a,-b+c),(a,b-c),
                    (a-c,b),(-a+c,b),(-a,b-c),(-a,-b+c)]
            rings.append([(x+s,y,z+t) for s,t in ring])
        return self.loft(rings,mat,tint)

    def make(self, col, name, asset, chamfer=0., segments=2, pivot=None, closed=True):
        mesh = bpy.data.meshes.new(name)
        if pivot is None:
            lo = [min(p[i] for p in self.v) for i in range(3)]
            hi = [max(p[i] for p in self.v) for i in range(3)]
            pivot = [(u+v)/2 for u,v in zip(lo,hi)]
        origin = projected(pivot)
        mesh.from_pydata([projected(p)-origin for p in self.v], [], self.f)
        mesh.update()
        bm = bmesh.new()
        bm.from_mesh(mesh)
        if closed:
            if any(not e.is_manifold for e in bm.edges):
                raise ValueError('Non-manifold stone '+name)
            bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
            if bm.calc_volume(signed=True) <= 0.:
                raise ValueError('Invalid solid volume '+name)
        bm.normal_update()
        uv = bm.loops.layers.uv.new('石面 · UV')
        colors = bm.verts.layers.float_color.new('wl_color')
        for v in bm.verts:
            v[colors] = (*self.col[v.index], 1.)
        materials = {mat:i for i,mat in enumerate(dict.fromkeys(self.mat))}
        for mat in materials:
            mesh.materials.append(mat)
        for f in bm.faces:
            idx = f.index
            f.smooth = idx in self.soft
            f.material_index = materials[self.mat[idx]]
            n = runtime(f.normal)
            mapping = self.uv[idx]
            for loop in f.loops:
                i = loop.vert.index
                st = mapping[i] if mapping else metric(self.v[i], n)
                loop[uv].uv = st
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()
        obj = bpy.data.objects.new(name, mesh)
        col.objects.link(obj)
        obj.location = origin
        if asset:
            obj['wl_asset'] = 'bridges/'+asset
        else:
            obj.display_type = 'WIRE'
            obj.hide_render = True
        bevel(obj, chamfer, segments)
        return obj


def instance(master, col, name, shift, asset=None):
    """Linked stone module. Editing the shared mesh updates all copies."""
    obj = master.copy()
    obj.name = name
    col.objects.link(obj)
    obj.location += projected(shift)
    if asset is not None:
        obj['wl_asset'] = 'bridges/'+asset
    return obj


def patina_group():
    """Object-space mineral streaks on dressed surfaces, retained as live GN.

    Streak direction follows gravity. The modifier only paints the exported
    wl_color field, leaving geometry, its metre UV and the snow masks untouched.
    """
    tree = bpy.data.node_groups.new('沿石缝的水迹 · 颜色属性', 'GeometryNodeTree')
    socket = tree.interface.new_socket
    socket(name='Geometry', in_out='INPUT', socket_type='NodeSocketGeometry')
    offset = socket(name='构件原点', in_out='INPUT', socket_type='NodeSocketVector')
    amount = socket(name='颜色强度', in_out='INPUT', socket_type='NodeSocketFloat')
    amount.default_value = .64
    amount.min_value, amount.max_value = 0.,1.
    socket(name='Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')

    def node(kind,x,y,label=''):
        n = tree.nodes.new(kind)
        n.location = x,y
        n.label = label
        return n
    link = tree.links.new
    src = node('NodeGroupInput',-980,140)
    pos = node('GeometryNodeInputPosition',-950,-94)
    world = node('ShaderNodeVectorMath',-742,-95,'桥局部坐标')
    world.operation='ADD'
    link(pos.outputs[0],world.inputs[0])
    link(src.outputs['构件原点'],world.inputs[1])
    scale=node('ShaderNodeVectorMath',-515,-95,'重力向下')
    scale.operation='MULTIPLY'
    scale.inputs[1].default_value=(7.0,6.7,.73)
    link(world.outputs[0],scale.inputs[0])
    noise=node('ShaderNodeTexNoise',-305,-95,'冲刷宽度')
    noise.inputs['Scale'].default_value=1.28
    noise.inputs['Detail'].default_value=2.1
    noise.inputs['Distortion'].default_value=.19
    link(scale.outputs[0],noise.inputs['Vector'])
    t = node('ShaderNodeValToRGB',-80,-155,'渗色 · 铁锈和浅藓')
    ramp = t.color_ramp
    ramp.interpolation='B_SPLINE'
    ramp.elements[0].position=.266
    ramp.elements[0].color=(.54,.553,.444,1)
    ramp.elements[1].position=.723
    ramp.elements[1].color=(.747,.789,.643,1)
    for k,rgb in ((.392,(.926,.893,.827)),(.526,(1.131,1.102,1.067)),(.627,(.947,.973,.883))):
        ramp.elements.new(k).color=(*rgb,1.)
    link(noise.outputs['Fac'],t.inputs[0])
    old = node('GeometryNodeInputNamedAttribute',-135,343,'人工底色')
    old.data_type='FLOAT_COLOR'
    old.inputs['Name'].default_value='wl_color'
    mix = node('ShaderNodeMixRGB',222,211,'叠色')
    mix.blend_type='MULTIPLY'
    link(src.outputs['颜色强度'],mix.inputs[0])
    link(old.outputs['Attribute'],mix.inputs[1])
    link(t.outputs[0],mix.inputs[2])
    write = node('GeometryNodeStoreNamedAttribute',440,240,'母文件与运行时共用')
    write.domain='POINT'
    write.data_type='FLOAT_COLOR'
    write.inputs['Name'].default_value='wl_color'
    link(src.outputs['Geometry'],write.inputs['Geometry'])
    link(mix.outputs[0],write.inputs['Value'])
    target=node('NodeGroupOutput',680,240)
    link(write.outputs['Geometry'],target.inputs['Geometry'])
    return tree,offset.identifier,amount.identifier


def patina(obj, preset, amount):
    group, loc, strength = preset
    mod = obj.modifiers.new('石根 · 涂层', 'NODES')
    mod.node_group = group
    if hasattr(mod,'properties') and hasattr(mod.properties,'inputs'):
        mod.properties.inputs[loc]['value'][:] = list(obj.location)
        mod.properties.inputs[strength]['value'] = float(amount)
    else:
        mod[loc] = list(obj.location)
        mod[strength] = float(amount)

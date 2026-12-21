"""Rebuild metric corner UVs on bevelled solids with a reversible GN field.

Blender's bevel can vary its internal UV interpolation by a few ULPs between
loads. Keep the original editable UV under this modifier. Assign the exposed
edges and the adjacent surfaces the same planar coordinates a stone cutter
would obtain after bevel. No inscription, individual wedge, arch liner,
wooden beam, or camera-only reference is part of this selection.
"""
from pathlib import Path
import bpy,statistics,sys

LABEL='石面展开 · 倒角后求值'
MAP='石面 · UV'
BEVELLED=('望柱 · 矮柱座','透孔 · 斜栏','透孔 · 顶板','桥头引坡 · 低槛',
          '玉带桥 · 挑梁与五垫','水痕 · 护脚头石')


def new_group():
    tree=bpy.data.node_groups.new(LABEL,'GeometryNodeTree')
    socket=tree.interface.new_socket
    socket(name='Geometry',in_out='INPUT',socket_type='NodeSocketGeometry')
    origin=socket(name='基准原点',in_out='INPUT',socket_type='NodeSocketVector')
    socket(name='Geometry',in_out='OUTPUT',socket_type='NodeSocketGeometry')
    def node(kind,x,y,label):
        n=tree.nodes.new(kind)
        n.location=x,y
        n.label=label
        return n
    link=tree.links.new
    src=node('NodeGroupInput',-1180,450,'保留底层 UV')
    normal=node('GeometryNodeInputNormal',-1180,0,'新切面')
    face=node('GeometryNodeFieldOnDomain',-979,0,'只读面法线')
    face.data_type='FLOAT_VECTOR'
    face.domain='FACE'
    link(normal.outputs[0],face.inputs[0])
    absolute=node('ShaderNodeVectorMath',-781,0,'三轴投影')
    absolute.operation='ABSOLUTE'
    link(face.outputs[0],absolute.inputs[0])
    axis=node('ShaderNodeSeparateXYZ',-580,0,'法线绝对值')
    link(absolute.outputs[0],axis.inputs[0])
    pos=node('GeometryNodeInputPosition',-1180,231,'本地顶点')
    shift=node('ShaderNodeVectorMath',-978,305,'米制石面')
    shift.operation='ADD'
    link(pos.outputs[0],shift.inputs[0])
    link(src.outputs['基准原点'],shift.inputs[1])
    flip=node('ShaderNodeVectorMath',-773,311,'纵向、跨向、向上')
    flip.operation='MULTIPLY'
    flip.inputs[1].default_value=(1,-1,1)
    link(shift.outputs[0],flip.inputs[0])
    comp=node('ShaderNodeSeparateXYZ',-577,310,'切面坐标')
    link(flip.outputs[0],comp.inputs[0])
    def binary(x,y,op,a,b):
        n=node('ShaderNodeMath',x,y,'')
        n.operation=op
        link(a,n.inputs[0])
        link(b,n.inputs[1])
        return n.outputs[0]
    nx,ny,nz=axis.outputs
    x,z,y=comp.outputs
    use_x=binary(-154,29,'GREATER_THAN',binary(-359,39,'MAXIMUM',ny,nz),nx)
    use_z=binary(-154,-201,'GREATER_THAN',nz,binary(-359,-195,'MAXIMUM',nx,ny))
    uv=node('ShaderNodeCombineXYZ',260,158,'米制 UV')
    for i,(condition,false,true) in enumerate(((use_x,z,x),(use_z,y,z))):
        s=node('GeometryNodeSwitch',61,164-i*227,'主向' if not i else '副向')
        s.input_type='FLOAT'
        link(condition,s.inputs[0])
        link(false,s.inputs[1])
        link(true,s.inputs[2])
        link(s.outputs[0],uv.inputs[i])
    store=node('GeometryNodeStoreNamedAttribute',459,306,MAP)
    store.data_type='FLOAT2'
    store.domain='CORNER'
    store.inputs['Name'].default_value=MAP
    link(src.outputs[0],store.inputs[0])
    link(uv.outputs[0],store.inputs['Value'])
    target=node('NodeGroupOutput',680,315,'')
    link(store.outputs[0],target.inputs[0])
    assert all(l.is_valid for l in tree.links)
    tree['base']=origin.identifier
    return tree


def parameter(o):
    # A linked duplicate can be translated without translating its UVs.
    # Recover the seed block's offset from its original, unmodified loops.
    m=o.data
    assert m.uv_layers.active.name==MAP
    uv=m.uv_layers.active.data
    delta=[[],[],[]]
    for f in m.polygons:
        nx,ny,nz=map(abs,f.normal)
        u=0 if max(ny,nz)>nx else 1
        v=1 if nz>max(nx,ny) else 2
        for j in f.loop_indices:
            p=m.vertices[m.loops[j].vertex_index].co
            for i,axis in enumerate((u,v)):
                delta[axis].append(uv[j].uv[i]*(-1 if axis==1 else 1)-p[axis])
    return [statistics.median(a) if a else fallback for a,fallback in zip(delta,o.location)]


def update(objects):
    group=None
    for obj in objects:
        if 'wl_asset' not in obj or LABEL in obj.modifiers:continue
        if not any(m.type=='BEVEL' for m in obj.modifiers):continue
        if not obj.name.split('.')[0].endswith(BEVELLED):continue
        for mat in obj.data.materials:
            assert mat['wl_kind'] in (4,7,9,15)
            assert mat['wl_part'] in (-1,-71,-73,-235,235,241)
        if group is None:group=new_group()
        mod=obj.modifiers.new(LABEL,'NODES')
        mod.node_group=group
        slot=group['base']
        if hasattr(mod,'properties') and hasattr(mod.properties,'inputs'):
            mod.properties.inputs[slot]['value'][:]=parameter(obj)
        else:
            mod[slot]=parameter(obj)
    return group is not None


if __name__=='__main__':
    out,*sources=sys.argv[sys.argv.index('--')+1:]
    dest=Path(out).resolve()
    dest.mkdir(exist_ok=False,parents=True)
    for source in sources:
        path=Path(source).resolve()
        bpy.ops.wm.open_mainfile(filepath=str(path))
        if update(bpy.context.scene.objects):
            if bpy.app.background:
                bpy.context.preferences.filepaths.file_preview_type='NONE'
            bpy.ops.wm.save_as_mainfile(filepath=str(dest/path.name),compress=True)

"""Inspect the same linear data channels in Blender. GL retains season and wind."""
from pathlib import Path
import json,bpy
from atelier import Materials, node

def pack(path):
    data=bpy.data.images.load(str(path.resolve()))
    data.colorspace_settings.name='Non-Color'
    data.alpha_mode='CHANNEL_PACKED'
    data.pack()
    data.filepath_raw='//'+path.name
    for layer in data.packed_files:layer.filepath='//'+path.name
    return data

def folio(folder):
    book=Materials(None)
    book.atlas=pack(folder/'feather.png')
    book.cover=pack(folder/'cortex.png')
    book.profiles=json.loads((folder/'profiles.json').read_text())
    # The legacy preview mixes premultiplied values. Restore straight
    # pigment for the fine opposed leaves at fractional coverage.
    n=book(38).node_tree
    tex=next(x for x in n.nodes if x.type=='TEX_IMAGE')
    split=next(x for x in n.nodes if x.type=='SEPXYZ')
    src=node(n.nodes,'ShaderNodeVectorMath','去预乘',-620,-446)
    src.operation='DIVIDE'
    n.links.new(tex.outputs['Color'],src.inputs[0])
    n.links.new(tex.outputs['Alpha'],src.inputs[1])
    n.links.new(src.outputs[0],split.inputs[0])
    return book

def cortex(ob,book):
    """One continuous UV seam. Derive the positive tangent Z from signed XY."""
    m=ob.data.materials[0].copy()
    ob.data.materials[0]=m
    m.name='32 · 水杉条裂'
    nt=m.node_tree
    bs=nt.nodes.get('Principled BSDF')
    coord=node(nt.nodes,'ShaderNodeTexCoord','米制',-1430,-66)
    scale=node(nt.nodes,'ShaderNodeVectorMath','轴向一米七五 · 周向九六厘米',-1217,-74)
    scale.operation='DIVIDE'
    scale.inputs[1].default_value=(1.75,.96,1.)
    nt.links.new(coord.outputs['UV'],scale.inputs[0])
    tex=node(nt.nodes,'ShaderNodeTexImage','皮层明度 · 粗糙度 · 切线',-993,-116)
    tex.image=book.cover
    nt.links.new(scale.outputs[0],tex.inputs['Vector'])
    split=node(nt.nodes,'ShaderNodeSeparateXYZ','粗糙度',-644,-72)
    nt.links.new(tex.outputs['Color'],split.inputs[0])
    nt.links.new(split.outputs['Z'],bs.inputs['Roughness'])
    signed=node(nt.nodes,'ShaderNodeVectorMath','切线 XY',-660,-311)
    signed.operation='MULTIPLY_ADD'
    signed.inputs[1].default_value=(2.,2.,0.)
    signed.inputs[2].default_value=(-1.,-1.,0.)
    nt.links.new(tex.outputs['Color'],signed.inputs[0])
    dot=node(nt.nodes,'ShaderNodeVectorMath','切面分量平方和',-407,-453)
    dot.operation='DOT_PRODUCT'
    nt.links.new(signed.outputs[0],dot.inputs[0])
    nt.links.new(signed.outputs[0],dot.inputs[1])
    rem=node(nt.nodes,'ShaderNodeMath','Z²',-201,-459)
    rem.operation='SUBTRACT';rem.inputs[0].default_value=1.
    nt.links.new(dot.outputs['Value'],rem.inputs[1])
    z=node(nt.nodes,'ShaderNodeMath','Z',38,-475)
    z.operation='SQRT'
    nt.links.new(rem.outputs[0],z.inputs[0])
    encode=node(nt.nodes,'ShaderNodeMath','Z × 0.5 + 0.5',249,-469)
    encode.operation='MULTIPLY_ADD'
    encode.inputs[1].default_value=.5;encode.inputs[2].default_value=.5
    nt.links.new(z.outputs[0],encode.inputs[0])
    mix=node(nt.nodes,'ShaderNodeCombineXYZ','切线法线',261,-207)
    for key in ('X','Y'):nt.links.new(split.outputs[key],mix.inputs[key])
    nt.links.new(encode.outputs[0],mix.inputs['Z'])
    normal=node(nt.nodes,'ShaderNodeNormalMap','条裂',490,-167)
    nt.links.new(mix.outputs[0],normal.inputs['Color'])
    nt.links.new(normal.outputs[0],bs.inputs['Normal'])
    light=node(nt.nodes,'ShaderNodeMath','明度',-414,-67)
    light.operation='MULTIPLY';light.inputs[1].default_value=2.
    nt.links.new(tex.outputs['Alpha'],light.inputs[0])
    tint=node(nt.nodes,'ShaderNodeVectorMath','皮层',-185,213)
    tint.operation='SCALE'
    nt.links.new(light.outputs[0],tint.inputs['Scale'])
    gamma=next(x for x in nt.nodes if x.type=='GAMMA')
    nt.links.new(gamma.outputs[0],tint.inputs[0])
    nt.links.new(tint.outputs[0],bs.inputs['Base Color'])
    bs.location=711,219
    nt.nodes.get('Material Output').location=1042,219

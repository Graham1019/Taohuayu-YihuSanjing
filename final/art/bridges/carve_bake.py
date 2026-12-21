"""Bake just the 55 mm occlusion of the carving. No sunlight or sky colour.

Pass an edited master to Blender with this script and -- PATH_TO_NEW_BLEND to
recompute the attribute after local sculpting. The wl_stone field is the
editable base pigment. wl_close_ao stores the raw, linear Cycles bake.
"""
import sys
from pathlib import Path
import bpy
import numpy as np


def read(data):
    values=np.empty((len(data),4),dtype='f')
    data.foreach_get('color',values.ravel())
    return values


def bake(sources):
    scene=bpy.context.scene
    layer=bpy.context.view_layer
    layers=[(o,o.hide_render,o.hide_get(),o.select_get()) for o in scene.objects]
    old=(scene.cycles.samples,scene.cycles.use_denoising,scene.cycles.device,
         scene.render.engine,scene.render.bake.target,layer.objects.active)
    name='wl_close_ao'
    originals=[]
    mat=bpy.data.materials.new('临时 · 近场闭塞')
    try:
        scene.render.engine='CYCLES'
        scene.cycles.samples=4
        scene.cycles.device='CPU'
        scene.cycles.use_denoising=False
        if mat.node_tree is None:
            mat.use_nodes=True
        graph=mat.node_tree
        node=graph.nodes.new('ShaderNodeAmbientOcclusion')
        node.inputs['Distance'].default_value=.055
        node.samples=32
        emit=graph.nodes.new('ShaderNodeEmission')
        graph.links.new(node.outputs['AO'],emit.inputs['Color'])
        graph.links.new(emit.outputs[0],next(n for n in graph.nodes if n.type=='OUTPUT_MATERIAL').inputs[0])
        for o,_,__,___ in layers:
            active=o in sources
            o.hide_render=not active
            o.hide_set(not active)
            o.select_set(active)
        layer.objects.active=sources[0]
        for o in sources:
            original=list(o.data.materials)
            originals.append((o,original))
            for i in range(len(original)):o.data.materials[i]=mat
            colors=o.data.color_attributes
            if name not in colors:colors.new(name=name,type='FLOAT_COLOR',domain='CORNER')
            index=colors.find(name)
            colors.active_color_index=index
            colors.render_color_index=index
        if bpy.ops.object.bake(type='EMIT',target='VERTEX_COLORS',use_clear=True)!={'FINISHED'}:
            raise RuntimeError('Occlusion bake failed')
        for o in sources:
            colors=o.data.color_attributes
            assert colors['wl_color'].domain=='POINT'
            if 'wl_stone' not in colors:
                src=read(colors['wl_color'].data)
                colors.new(name='wl_stone',type='FLOAT_COLOR',domain='POINT')
                colors['wl_stone'].data.foreach_set('color',src.ravel())
            raw=read(colors[name].data)[:,0].clip(0.,1.)
            if raw.max()<.12 or not np.all(np.isfinite(raw)):raise ValueError('Empty bake')
            src=read(colors['wl_stone'].data)
            ids=np.empty(len(raw),dtype='i')
            o.data.loops.foreach_get('vertex_index',ids)
            peak=np.zeros(len(src),dtype='f')
            np.maximum.at(peak,ids,raw)
            mean=np.bincount(ids,weights=raw)/np.maximum(1.,np.bincount(ids))
            amount=.42*mean+.58*peak
            # Damp only the indirect contact. The scene's directional
            # probes and shadow map still light the complete component.
            src[:,:3]*=(.752+.248*np.sqrt(amount))[:,None]
            colors['wl_color'].data.foreach_set('color',src.ravel())
            colors.active_color_index=colors.find('wl_color')
            colors.render_color_index=colors.find('wl_color')
            o['carving_ao_mm']=55.
            o['carving_ao_mean']=float(amount.mean())
            o.data.update()
    finally:
        for o,slots in originals:
            for i,slot in enumerate(slots):o.data.materials[i]=slot
        for o,hide,view,select in layers:
            o.hide_render=hide
            o.hide_set(view)
            o.select_set(select)
        (scene.cycles.samples,scene.cycles.use_denoising,scene.cycles.device,
         scene.render.engine,scene.render.bake.target,layer.objects.active)=old
        bpy.data.materials.remove(mat)


if __name__=='__main__':
    dest=Path(sys.argv[sys.argv.index('--')+1]).resolve()
    if dest.exists() or dest.suffix!='.blend':raise ValueError('Supply a new .blend path')
    sources=[o for o in bpy.context.scene.objects
             if o.get('wl_asset','').endswith(('-cm','-cd','-cf'))]
    if len(sources)!=3:raise ValueError('Select a Sudi bridge master')
    bake(sources)
    if bpy.app.background:
        bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(dest), compress=True)

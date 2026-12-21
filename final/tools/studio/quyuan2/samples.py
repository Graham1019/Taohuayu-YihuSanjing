"""Use the saved bay master to make an eight-piece GL transfer fixture.

Run in Blender on BaySurfaces.blend, with -- <fresh-directory>. The top
left comparison board is used for the derived walnut channel on this
unsaved export copy only. The master retains the original CC0 control.
"""
import json
import math
from pathlib import Path
import sys

import bpy

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parents[2]/'art'/'sources'/'quyuan'))
import fibres
import master
import pack

def run(out):
    out.mkdir(parents=True,exist_ok=False)
    sc=bpy.context.scene
    raw=next(o for o in sc.objects if o.type=='MESH' and o.data.name=='raw')
    png=out/'fibre.png'
    master.png(png,fibres.surface('walnut').tobytes())
    art=master.material(dict(key='fibre',index=24,label='木质纤维',repeat=[1.,1.],color='83583a'),png)
    raw.data.materials[0]=art
    mesh=raw.data
    for j,loop in enumerate(mesh.loops):
        p=mesh.vertices[loop.vertex_index].co
        mesh.uv_layers.active.data[j].uv=(p.x+.885+.5,p.z-.29+.5)
    slots={}
    for ob in sc.objects:
        if ob.type!='MESH':
            continue
        mat=ob.data.materials[0]
        i=int(mat['wl_part'])-520
        tile=mat.node_tree.nodes['Data'].image
        assert tile['layer']==i+17 and i not in slots
        assert tuple(tile['pitch_m'])==pack.schema.get(tile['tile_key'],(1.,1.))
        center=sum((v.co for v in ob.data.vertices[1:]),ob.data.vertices[0].co.copy())/4
        srgb=bytes(round(x*255) for x in mat['wl_srgb']).hex()
        slots[i]=dict(id=tile['tile_key'],layer=i,name=mat.name,
                      centre=[round(center.x,5),round(center.z,5)],pitch=list(tile['pitch_m']),
                      srgb=srgb,kind=mat['wl_kind'])
        ob['wl_asset']='verify/tiles'
    assert set(slots)==set(range(8))
    fov=2*math.degrees(math.atan(1.25/6))
    (out/'board.txt').write_text(f'board @ 2 0 0 0 6.37 0 64 3 0 64 0 {fov:.10f} empty\n')
    (out/'transfer.json').write_text(json.dumps(dict(processor='CPU',tiles=[slots[i] for i in range(8)],
         physical_width=2.5,physical_height=1.25,side=.5),ensure_ascii=False,indent=2),encoding='utf8')
    bpy.context.view_layer.update()
    master.export.main(out/'loops')

if __name__=='__main__':
    run(Path(sys.argv[sys.argv.index('--')+1]).resolve())

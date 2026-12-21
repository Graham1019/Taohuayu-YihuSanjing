"""Blender CLI preflight. Read the current file, never save it."""
import bpy,json,sys,hashlib
from collections import Counter
from pathlib import Path
def main(out):
    source=Path(bpy.data.filepath)
    sc=bpy.context.scene
    images=[i for i in bpy.data.images if i.source in {'FILE','TILED','MOVIE','SEQUENCE'} and i.users]
    external=[i.name for i in images if not i.packed_file]
    external.extend(v.name for v in bpy.data.libraries if not v.packed_file)
    external.extend(v.name for v in bpy.data.fonts if v.users and v.filepath!='<builtin>' and not v.packed_file)
    objects=list(sc.objects)
    nodes={g.name:dict(nodes=len(g.nodes),links=len(g.links))
            for g in bpy.data.node_groups if g.type=='GEOMETRY' and g.users}
    assets=sorted(set(o['wl_asset'] for o in objects if 'wl_asset' in o))
    res=dict(file=source.name,version=bpy.app.version_string,sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
             scene=sc.name,metres=sc.unit_settings.scale_length,assets=assets,objects=Counter(o.type for o in objects),
             collections=len(bpy.data.collections),geometry_nodes=nodes,tagged=sum('wl_asset' in o for o in objects),
             modifiers=Counter(m.type for o in objects for m in o.modifiers),
             material_count=len(bpy.data.materials),shape_keys=len(bpy.data.shape_keys),
             packed_images=sorted(i.name for i in images if i.packed_file),
             uv_layers=sum(len(m.uv_layers) for m in bpy.data.meshes),external=external)
    out.parent.mkdir(exist_ok=True,parents=True)
    out.write_text(json.dumps(res,sort_keys=True,indent=2,ensure_ascii=False)+'\n',encoding='utf8')
    if external:raise RuntimeError('Unpacked dependency on '+source.name+': '+str(external))
if __name__=='__main__':
    main(Path(sys.argv[sys.argv.index('--')+1]).resolve())

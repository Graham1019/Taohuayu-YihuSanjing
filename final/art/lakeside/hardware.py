"""BVH connectivity diagnostics on evaluated independent parts. Run on one open .blend."""
from pathlib import Path
import sys,json,bpy
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'bridges'))
from contacts import examine
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]);out.mkdir(exist_ok=True,parents=True)
objects={}
for o in bpy.context.scene.objects:
    name=o.get('wl_asset','').split('/')[-1]
    if name:
        objects.setdefault(name,[]).append(o)
# Use Blender's capped bevel result when the asset has live cable splines.
extras=[]
dg=bpy.context.evaluated_depsgraph_get()
for parts in objects.values():
    for i,o in enumerate(parts):
        if o.type=='MESH':continue
        mesh=bpy.data.meshes.new_from_object(o.evaluated_get(dg),depsgraph=dg)
        copy=bpy.data.objects.new(o.name+' · 诊断',mesh)
        mat=o.matrix_world.copy()
        parts[i]=copy
        extras.append((copy,mat))
for ob,mat in extras:
    bpy.context.scene.collection.objects.link(ob)
    ob.matrix_world=mat
bpy.context.view_layer.update()
for key,parts in sorted(objects.items()):
    ret=examine(parts)
    (out/(key+'.json')).write_text(json.dumps(ret,ensure_ascii=False,indent=2))
    print('CHECK',key,ret['shells'],ret['sets'])

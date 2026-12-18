"""Exchange copy for other DCCs. Runtime semantics come from the evaluated WLX export."""
from pathlib import Path
import bpy,sys,struct,json
dst=Path(sys.argv[sys.argv.index('--')+1]).resolve()
dst.parent.mkdir(parents=True,exist_ok=True)
bpy.ops.object.select_all(action='DESELECT')
for o in bpy.context.scene.objects:
    if 'wl_asset' in o:
        o.select_set(True)
        if o.type=='MESH':o.modifiers.new('Exchange triangle order','TRIANGULATE')
assert bpy.context.selected_objects
bpy.ops.export_scene.gltf(filepath=str(dst),export_format='GLB',export_yup=True,
    use_selection=True,export_apply=True,export_extras=True,export_texcoords=True,
    export_normals=True,export_tangents=True,export_animations=False,export_cameras=False,
    export_lights=False)
data=dst.read_bytes(); assert data[:4]==b'glTF'
n=struct.unpack_from('<I',data,12)[0]
doc=json.loads(data[20:20+n])
mesh=[p for m in doc['meshes'] for p in m['primitives']]
print('GLB',len(doc['nodes']),'nodes,',len(mesh),'primitives,',len(doc['materials']),'materials',set(tuple(sorted(p['attributes'])) for p in mesh))
assert all('wl_asset' in node['extras'] for node in doc['nodes'] if 'mesh' in node)

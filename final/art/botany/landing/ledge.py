"""Join the three-face shoulder to the existing top UV, leaving the sharp wall.

Run in Blender on a copy of Bank.blend with -- <empty output path>. All
positions, sharpness, custom normals and both editable shape keys survive.
Re-exporting the saved master requires no script. Face numbers are zero-based.
"""
from pathlib import Path
import sys
import bpy

def joint(mesh):
    uv=mesh.uv_layers.active.data
    top={}
    for num in (958,893,1026,1028):
        for loop in mesh.polygons[num].loop_indices:
            key=mesh.loops[loop].vertex_index
            coord=uv[loop].uv.copy()
            if key in top and (coord-top[key]).length>1.e-6:
                raise ValueError('Multiple charts at vertex %s'%key)
            top[key]=coord
    for n,expected in enumerate(((497,464,498),(464,465,498),(498,465,499)),959):
        f=mesh.polygons[n]
        if tuple(f.vertices)!=expected:raise ValueError('Edited topology. Review the shoulder by hand.')
        a,b,c=map(top.__getitem__,expected)
        if (b-a).cross(c-a)<.0001:raise ValueError('Inverted or collapsed UV')
        for loop in f.loop_indices:uv[loop].uv=top[mesh.loops[loop].vertex_index]
    mesh.update()

if __name__=='__main__':
    out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
    out.mkdir(exist_ok=False,parents=True)
    ob,=(x for x in bpy.context.scene.objects if x.get('wl_asset')=='botany/schist-0')
    joint(ob.data)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Bank.blend'),compress=True,relative_remap=False)

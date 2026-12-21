"""Fit the two edited high resolution bodies to a new copy of FuxingCourts.

Blender -b FuxingCourts.blend -t 1 --python-exit-code 1 -P refit_guardians.py -- NEW_DIRECTORY
Edit clay vertices only and retain the local transforms. Separate eye, tooth,
paw and ribbon objects can be adjusted directly after fitting.
"""
from pathlib import Path
import sys
import bpy
import bmesh

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from carving import fit
from guardians import GNEISS


def main(folder):
    out=folder/'FuxingCourts.blend'
    if out.exists():raise FileExistsError(out)
    if not bpy.data.filepath:raise ValueError('Open FuxingCourts.blend first')
    bodies=[ob for ob in bpy.context.scene.objects if ob.get('sculpt_source')]
    if len(bodies)!=2:raise ValueError('Expected the two carved bodies')
    for shell in bodies:
        src=bpy.data.objects[shell['sculpt_source']]
        if src.matrix_basis!=shell.matrix_basis or src.parent!=shell.parent:raise ValueError('Restore the local transform on '+src.name)
        bm=bmesh.new()
        bm.from_mesh(src.data)
        if not all(v.is_manifold for v in bm.verts) or not all(e.is_contiguous for e in bm.edges):
            raise ValueError('Repair open surfaces on '+src.name)
        bm.free()
        old=shell.data
        fit(src,shell,shell['fit_target'],GNEISS,shell['stone_seed'])
        if not old.users:bpy.data.meshes.remove(old)
        shell.data.name=shell.name
    folder.mkdir(parents=True,exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True)


if __name__=='__main__':
    main(Path(sys.argv[sys.argv.index('--')+1]))

"""Recess the closed lime gable tops within the roof bed. No tile is moved."""
from pathlib import Path
import hashlib, json, sys
sys.dont_write_bytecode = True
ART = Path('final/art/architecture').resolve()
sys.path[:0] = [str(ART/'yinxun/court'), str(ART/'yinxun'), str(ART)]
import bpy
from stamp import pieces, reset_browser_directory

SOURCE = '40d86c3fe89950f9403acea071b968bfaf50028d9083f2d8c7c984df42f27767'
AFTER_SEATS = {
    'quay-s': '4fbc63cda51889173cd526b9e65956f9f456853d4a02004b4d9276a4bea9e0fc',
    'quay-m': 'cabf50774cfa0c74068653be5d5cbaefa93f3d355adec6ae3c9d5533b0accd1d',
    'quay-d': 'bb772d18a5b8aa277eee19ec0a6abeae6c914df66948b461e40df669fcad4464',
    'quay-f': 'cbff4eff4b8bffa19879552aadbe487b05da3adade8bb0111bb274ffd1b9a544',
}
INSET = .008

def require(ok, note):
    if not ok:
        raise ValueError(note)

def previous(path):
    sha = hashlib.sha256(path.read_bytes()).hexdigest()
    if sha == SOURCE:
        return True
    # Accept a replay from either earlier entry point if each intermediate
    # stream belongs to this file and cooks to the same previous geometry.
    import numpy as np
    from verify_court import read
    for key in AFTER_SEATS:
        file = path.parent/'wlx/architecture'/(key+'.wlx')
        if not file.is_file():
            return False
        with np.load(file,allow_pickle=False) as src:
            if json.loads(str(src['meta']))['sha256'] != sha:
                return False
    _,_,data = read(path.parent,'quay')
    return all(data[k]['sha256']==v for k,v in AFTER_SEATS.items())

def seat(side):
    ob = bpy.data.objects['茶舍 · 歇山 · '+side+'坡 · S']
    mesh = ob.data
    walls = [p for p in pieces(ob) if len(p.points)==38 and len(p.faces)==21
             and all(mesh.materials[f.material_index]['wl_kind']==8 for f in p.faces)]
    require(len(walls)==1, 'Expected a single plaster gable')
    wall = walls[0]
    require(abs(wall.lo.z-3.484802)<.000005 and abs(wall.hi.z-4.814)<.000005 and
            abs(wall.size.x-.133)<.000005 and abs(wall.c.y-3.176)<.000005,
            'Unexpected gable dimensions')
    moving = set()
    # Two end panels, each with a horizontal sill and 17 points above it.
    for start in (0,19):
        ring = wall.points[start:start+19]
        for k,v in enumerate(ring):
            bottom = abs((ob.matrix_world @ v.co).z-wall.lo.z)<.000005
            require(bottom==(k<2), 'Changed sill order')
            if not bottom:
                v.co.z -= INSET
                moving.add(v.index)
    require(len(moving)==34, 'Gable rim')
    uv = mesh.uv_layers.active.data
    # End panels remain in their original plane charts. The continuous
    # return chart is shorter by 8 mm on approach and a further 8 on exit.
    for j,f in enumerate(wall.faces):
        require(len(f.vertices)==(19 if j in (0,20) else 4),'Unexpected perimeter')
        for vid,key in zip(f.vertices, f.loop_indices):
            if vid in moving:
                uv[key].uv.y -= INSET
            elif j==19:
                uv[key].uv.y -= 2.*INSET
    mesh.update()
    return len(moving)

def main(dest):
    path = Path(bpy.data.filepath)
    out = Path(dest)/'QuyuanTerrace.blend'
    if out.exists():
        raise FileExistsError(out)
    require(path.name==out.name and previous(path),'Expected both tea seats to be fitted first')
    print({side:seat(side) for side in '东西'},flush=True)
    bpy.context.view_layer.update()
    reset_browser_directory()
    require(not any(p.startswith('/') and not p.startswith('//') for p in bpy.utils.blend_paths(absolute=False)),
            'Machine-dependent source link')
    for scene in bpy.data.scenes:
        if not scene.render.filepath.startswith('//'):
            scene.render.filepath = '//preview/'
    out.parent.mkdir(exist_ok=True,parents=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True,relative_remap=False)

if __name__=='__main__':
    main(sys.argv[sys.argv.index('--')+1])

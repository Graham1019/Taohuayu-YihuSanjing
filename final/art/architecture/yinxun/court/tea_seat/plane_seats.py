"""Plane the outer top shoulder of four small blocks under the old tea-house slopes."""
from pathlib import Path
import hashlib, json, sys
sys.dont_write_bytecode = True
ART = Path('final/art/architecture').resolve()
sys.path[:0] = [str(ART/'yinxun/court'), str(ART/'yinxun'), str(ART)]
import bpy
from stamp import pieces, reset_browser_directory

ORIGINAL = '89ae11ac19013f8e4bf77c2472e2b82245689d6af961dd2b4810ea93b1b9b7e9'
FITTED = {
    'quay-s':'4fbc63cda51889173cd526b9e65956f9f456853d4a02004b4d9276a4bea9e0fc',
    'quay-m':'c064ab614aaeeaa0c8ff651becb21e3f40d02a03ac1613f74258d1a2e0ea9d21',
    'quay-d':'c8b5184dc76990afcfa1f79a3738971cd63856a14db303e86bfb65d1098de2e8',
    'quay-f':'cbff4eff4b8bffa19879552aadbe487b05da3adade8bb0111bb274ffd1b9a544',
}
# Cross sections from the saved fir pad and elm cap at the midpoint of each gable.
# The roof bed rises 23.65 mm over the clear 91.15 mm of the upper shoulder.
CUTS = {
    'M':('Fir', (.159280,.218648,.074572), 3.148718, .010),
    'D':('Elm', (.107152,.249056,.044888), 3.160664, .0235),
}

def require(ok, note):
    if not ok:
        raise ValueError(note)

def original(path):
    sha = hashlib.sha256(path.read_bytes()).hexdigest()
    if sha == ORIGINAL:
        return True
    # The same previous-stage Blender file after procedural replay has a
    # different compressed SHA. Bind it to its own WLX and cooked streams.
    from verify_court import read
    import numpy as np
    for layer in FITTED:
        file = path.parent/'wlx/architecture'/(layer+'.wlx')
        if not file.is_file():
            return False
        with np.load(file, allow_pickle=False) as data:
            if json.loads(str(data['meta']))['sha256'] != sha:
                return False
    _,_,stats = read(path.parent,'quay')
    return all(stats[name]['sha256']==value for name,value in FITTED.items())

def plane(side, layer):
    wood, size, top, fall = CUTS[layer]
    ob = bpy.data.objects['茶舍 · '+side+'柱枋 · '+layer]
    found = [q for q in pieces(ob) if len(q.points)==16 and len(q.faces)==10
             and abs(q.c.y-3.176)<.000005 and abs(q.hi.z-top)<.000005
             and all(abs(x-y)<.000005 for x,y in zip(q.size,size))]
    require(len(found)==1,'Expected one middle '+wood+' block')
    piece = found[0]
    mesh = ob.data
    require(all(mesh.materials[f.material_index].name.startswith(wood+' |') for f in piece.faces),
            'Unexpected stock')
    pts = piece.points
    # The outward upper arris and the bevel immediately below it are
    # vertices 5,6 of each ring on both façades. No lower end moves.
    selected = [pts[i] for i in (5,6,13,14)]
    for v in selected:
        p = ob.matrix_world @ v.co
        require((piece.c.x-p.x)*(1 if side=='西' else -1)>.04 and p.z>top-.010,
                'Not a high outboard arris')
        v.co.z -= fall
    uv = mesh.uv_layers.active.data
    ids = {v.index for v in selected}
    # Keep the horizontal end-grain coordinate. On the running faces
    # leave U along the timber and develop V over the new section.
    v_index = 0.
    for j,f in enumerate(piece.faces):
        if j==0 or j==9:
            require(len(f.vertices)==8,'Missing head')
            for key,idx in zip(f.vertices, f.loop_indices):
                if key in ids:
                    uv[idx].uv.y -= fall
            continue
        k = j-1
        a,b = pts[k],pts[(k+1)%8]
        require(tuple(f.vertices[:2])==(a.index,b.index),'Profile sequence')
        dist = (a.co-b.co).length
        if k<4:
            v_index = uv[f.loop_indices[1]].uv.y
            continue
        for idx,offset in zip(f.loop_indices,(0.,dist,dist,0.)):
            uv[idx].uv.y = v_index+offset
        v_index += dist
    mesh.update()
    return [v.index for v in selected]

def main(target):
    path = Path(bpy.data.filepath)
    dest = Path(target)/'QuyuanTerrace.blend'
    if dest.exists():
        raise FileExistsError(dest)
    require(path.name==dest.name and original(path),'Expected the completed south eave from d79d72e')
    edits = {side+level:plane(side,level) for side in ('西','东') for level in ('M','D')}
    print(json.dumps(edits,ensure_ascii=False),flush=True)
    bpy.context.view_layer.update()
    reset_browser_directory()
    require(not any(p.startswith('/') and not p.startswith('//') for p in bpy.utils.blend_paths(absolute=False)),
            'Machine-dependent source link')
    for scene in bpy.data.scenes:
        if not scene.render.filepath.startswith('//'):
            scene.render.filepath='//preview/'
    dest.parent.mkdir(exist_ok=True,parents=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.ops.wm.save_as_mainfile(filepath=str(dest.resolve()),compress=True,relative_remap=False)

if __name__=='__main__':
    main(sys.argv[sys.argv.index('--')+1])

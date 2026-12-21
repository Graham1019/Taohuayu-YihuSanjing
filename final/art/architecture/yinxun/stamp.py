"""Tag the existing east bay without altering positions, normals, UVs or pigments.

Open the *original* QuyuanPavilion.blend in Blender 5.3 and run this file with
-- path/to/new-folder [--returns] [--south]. The second option tags the
old post and foot by the first pair of windows facing the pond.
For the corresponding source revision see README.md.
The production edit imports these routines before fitting new stock.
"""
from pathlib import Path
from collections import defaultdict
from dataclasses import dataclass
import sys
import bpy
from mathutils import Vector


@dataclass
class Piece:
    points: list
    faces: list
    lo: Vector
    hi: Vector

    @property
    def c(self):
        return .5 * (self.lo + self.hi)

    @property
    def size(self):
        return self.hi - self.lo


def pieces(ob):
    """Keep the connected pieces, local coordinates and original face order."""
    mesh = ob.data
    fore = list(range(len(mesh.vertices)))

    def find(i):
        while i != fore[i]:
            fore[i] = fore[fore[i]]
            i = fore[i]
        return i
    for edge in mesh.edges:
        a, b = map(find, edge.vertices)
        fore[b] = a

    points, faces = defaultdict(list), defaultdict(list)
    for p in mesh.vertices:
        points[find(p.index)].append(p)
    for f in mesh.polygons:
        faces[find(f.vertices[0])].append(f)
    for k, v in points.items():
        xyz = list(zip(*(ob.matrix_world @ p.co for p in v)))
        yield Piece(v, faces[k], Vector(tuple(map(min, xyz))), Vector(tuple(map(max, xyz))))


def tag(ob, piece, face, mat):
    name = ob.name
    x, y, z = piece.c
    w, d, h = piece.size
    kind = mat["wl_kind"]
    side = face.normal
    if name.startswith("白台 · 东登级"):
        if d < .45 or w > .5:
            return 513
        if w < .12:
            return 512
        return 511 if side.z > .80 else 510

    if name.startswith(("下檐 · 东瓦", "下檐 · 东坡")):
        if kind == 7:
            if "筒瓦当" in name or (w < .12 and x > 4.6 and (h > .052 or "瓦当" in mat.name)):
                return 508
            return 507
        if kind == 6:
            return 506
        if kind == 5:
            return 504 if len(face.vertices)>4 and "瓦" in name else 502
        return None

    if name.startswith("下层 · 北柱枋") and not (x > 2.9 and z < 3.3):
        return None
    if kind == 4:
        return 509
    if kind == 9:
        return 515 if "铜" in mat.name else None
    if kind == 6:
        return 505
    if kind != 5:
        return None
    if "柱枋" in name:
        if name.endswith("· S") and h > 2.5:
            return 504 if abs(side.z) > .90 else 501
        if len(face.vertices) > 4 and h < .4 and d > w*2:
            return 504
        return 502
    if "折栏" in name or "转角" in name or "倚栏" in name:
        return 514 if z>.53 and h < .13 else 503
    if len(face.vertices) > 4 and h > 1. and abs(side.z) > .9:
        return 504
    if "杉木地坪" in name and abs(side.x) > .96 and w > .5:
        return 504
    return 503


def assign(targets, picker=tag):
    for obj in sorted(bpy.context.scene.objects, key=lambda o: o.name):
        if 'wl_asset' not in obj or not obj.name.startswith(targets):
            continue
        mesh = obj.data
        if mesh.attributes.get('wl_part') or any(m.get("wl_part",-1)!=-1 for m in mesh.materials):
            raise ValueError("Already tagged: "+obj.name)
        slots = {}
        for part in pieces(obj):
            for f in part.faces:
                mat = mesh.materials[f.material_index]
                code = picker(obj, part, f, mat)
                if code is None:
                    continue
                name = f"QY-{code} · {mat.name}"
                if name not in slots:
                    if name not in bpy.data.materials:
                        copy = mat.copy()
                        copy.name = name
                        copy['wl_part'] = float(code)
                    slots[name] = len(mesh.materials)
                    mesh.materials.append(bpy.data.materials[name])
                f.material_index = slots[name]
        mesh.update()
    bpy.context.view_layer.update()


SOUTH = ("下层 · 南右扇", "下层 · 南 · 倚栏")
SOUTH_POST = "下层 · 南柱枋 · "


def south_member(ob,piece):
    """Use the old post axis. Leave the top block and opposite post alone."""
    if abs(piece.c.x-1.305384)>.00001 or abs(piece.c.y+3.307)>.00001:
        return None
    return {('S',80):501, ('M',16):509, ('M',140):509, ('D',60):505}.get(
        (ob.name[-1],len(piece.points)))


def south_stamp(ob,piece,face,mat):
    part=south_member(ob,piece)
    return 504 if part==501 and len(face.vertices)>4 else part


def apply(returns=False,south=False):
    if bpy.context.scene.get("east_bay_reference"):
        raise ValueError("Already fitted. Select the original pavilion to audit legacy slots.")
    assign(("下层 · 东", "下层 · 北柱枋", "白台 · 东登级", "白台 · 杉木地坪",
            "下檐 · 东瓦", "下檐 · 东坡", "东 · 折栏", "东 · 转角"))
    if returns:
        assign(SOUTH)
    if south:
        assign((SOUTH_POST,),south_stamp)


def reset_browser_directory():
    # The first-round Shading workspace retained a Save As history entry.
    # Short RNA assignments leave trailing bytes in this fixed-size field.
    # Clear only that browser location; asset links stay untouched.
    for screen in bpy.data.screens:
        for area in screen.areas:
            for space in area.spaces:
                if space.type=='FILE_BROWSER' and space.params:
                    params=space.params
                    old=params.directory
                    if old and old!=b'//':
                        params.directory=b'/'*len(old)
                        params.directory=b'//'


def save(dst):
    path = Path(dst).resolve() / "QuyuanPavilion.blend"
    if path.exists():
        raise FileExistsError(path)
    path.parent.mkdir(exist_ok=True, parents=True)
    reset_browser_directory()
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)


if __name__ == "__main__":
    options=sys.argv[sys.argv.index("--")+2:]
    apply(returns="--returns" in options,south="--south" in options)
    save(sys.argv[sys.argv.index("--")+1])

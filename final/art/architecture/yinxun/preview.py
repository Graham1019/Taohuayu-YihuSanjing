"""Check a saved master under its own studio light, without saving changes.

Usage: blender -b .../QuyuanPavilion.blend -P .../preview.py -- output/ bay frame bed pull
The generated images show Blender geometry and preview pigments only.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))

import bpy
from math import radians, tan
from mathutils import Vector
from woodshop import camera, group
from registration import local

# Copied from the repeatable east-bay field checks (OpenGL E, U, S).
VIEWS = {
    "bay":   ((-1690.56, 2.85, -890.43), (-1694.89, 3.94, -891.33), 54),
    "frame": ((-1693.32, 3.27, -891.77), (-1695.33, 3.65, -890.24), 48),
    "beam":  ((-1692.10, 4.35, -892.72), (-1695.07, 5.30, -890.99), 43),
    "post":  ((-1693.14, 2.65, -892.22), (-1695.06, 2.4, -891.50), 44),
    "step":  ((-1690.83, 2.33, -892.724),(-1693.56, 1.728, -892.74), 43),
    "sill":  ((-1691.82, 2.14, -890.55), (-1693.98, 1.734, -892.51), 45),
    "eave":  ((-1690.85, 5.10, -888.98), (-1694.24, 5.486, -891.68), 29),
    "tile":  ((-1690.604, 7.50, -890.81),(-1693.94, 6.204, -891.442),35),
    "end":   ((-1691.58, 5.14, -891.61), (-1694.02, 5.97, -891.59),38),
    "glance":((-1693.97, 3.61, -889.15), (-1695.17, 3.91, -893.61),51)
}

def close_up(key):
    """Camera in the walk slate, instantiated only in the preview session."""
    slate=Path(__file__).resolve().parents[3]/"tools/studio/quyuan2/stations.txt"
    for row in slate.read_text(encoding="utf-8").splitlines():
        args=row.split()
        if len(args)==15 and args[0]==key and args[1:3]==["@","1"]:
            values=tuple(float(x) for x in args[7:14])
            return values[:3],values[3:6],values[6]
    raise ValueError(f"Unknown east-bay view: {key}")


def add_cameras(keys=None):
    def p(t):
        return Vector(local((t[0],-t[2],t[1])))
    title="96 · 东次间复核 | East bay"
    coll=bpy.data.collections.get(title) or group(title)
    for key in keys or VIEWS:
        if bpy.data.objects.get('East.'+key): continue
        eye,at,angle=VIEWS[key] if key in VIEWS else close_up(key)
        cam=camera(coll, "East." + key, p(eye), p(at), 18.*9./16./tan(radians(.5*angle)))
        cam["survey_frame"] = [1920,1080]
        cam["vertical_fov"] = angle
        cam.hide_set(True)

def render(directory,keys):
    sc = bpy.context.scene
    add_cameras(keys)
    sc.render.engine='CYCLES'
    sc.cycles.device='CPU'
    sc.cycles.samples=6
    sc.cycles.use_denoising=True
    sc.cycles.max_bounces=4
    sc.cycles.seed=1566
    sc.render.resolution_x=1152
    sc.render.resolution_y=648
    sc.render.resolution_percentage=100
    sc.render.image_settings.file_format='PNG'
    directory=Path(directory).resolve()
    directory.mkdir(parents=True,exist_ok=True)
    for key in keys or VIEWS:
        sc.camera=bpy.data.objects['East.'+key]
        sc.render.filepath=str(directory/(key+'.png'))
        bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    dst,*args=sys.argv[sys.argv.index('--')+1:]
    render(dst,args)

"""Trace sightlines through the first pond-facing pair of shutters.

Run in Blender with the pavilion open and -- output.json. This measures
physical apertures in the evaluated geometry, independent of shading and LOD.
"""
from pathlib import Path
import json
import sys
sys.dont_write_bytecode=True
sys.path[:0]=[str(Path(__file__).resolve().parent),str(Path(__file__).resolve().parents[1])]

from mathutils import Vector
from check_quyuan import evaluated
from registration import CAMERAS,local
from preview import close_up


def eye(name):
    if name in CAMERAS:
        return Vector(local([row[3] for row in CAMERAS[name]['matrix_world']]))
    (x,z,south),_,_=close_up(name)
    return Vector(local((x,-south,z)))


def aperture(tree,start):
    nx,nz=101,151
    near=through=0
    for i in range(nx):
        x=1.434+1.432*(i+.5)/nx
        for j in range(nz):
            point=Vector((x,-3.172,.706+2.27*(j+.5)/nz))
            ray=point-start
            normal=ray.normalized()
            hit=tree.ray_cast(start,normal,ray.length+9.)[3]
            if hit is None or hit>ray.length+.135:
                near+=1
            if hit is None:
                through+=1
    return dict(rays=nx*nz,clear_to_sash=near,clear_to_nine_m_beyond=through)


def run(output):
    tree,_=evaluated()
    views=('K1A1575','K1A1566','K1A1558','O02','across','vault','waterdoor')
    result={key:aperture(tree,eye(key)) for key in views}
    output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')


if __name__=='__main__':
    run(Path(sys.argv[sys.argv.index('--')+1]))

"""Recreate both narrow planting beds in a fresh file, at ground level.

Blender E,N,U. X and Y are offsets from the corresponding surveyed tree.
Z is relative to the lake datum. Keep only one bed and one LOD visible.
"""
import sys
from pathlib import Path
from math import atan2
from typing import NamedTuple
import argparse
import bpy

here=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(here))
from landing import Site, Paint, unpack, scan, distribution, gravel, litter, reed, folder
from atelier import clear_browser_history


class Border(NamedTuple):
    name:str
    label:str
    seed:int
    du:float
    dv:float
    nx:float
    ny:float
    width:float
    margin:float
    clumps:tuple

    @property
    def heading(self):
        return atan2(self.nx,-self.ny)


# Inward normals follow the tangent measured at the middle of each trunk.
# Retain a larger patch of topsoil at the softly sloping northern bench.
BORDERS=(
    Border('reed','岸侧细冠',93881,.136,.463,.99989,-.01467,.065,.204,
           ((-.49,.066,.106),(-.148,.079,.079),(.15,.049,.113),(.397,.085,.064))),
    Border('flare','林缘展冠',65219,-.385,.071,.89251,.45103,-.013,.105,
           ((-.628,.045,.061),(-.216,.063,.122),(.274,.092,.095),(.564,.093,.07)))
)


DATUM='Bed centres E,S  reed (-1657.32,-898.72)   flare (-1657.643,-907.021). Local East, North, lake datum.'


def build(args,*,filename='QuyuanVerge.blend',title='曲院 · 双杉路侧',datum=DATUM,
          styles=BORDERS,site_class=Site,detail=None,scatter=distribution):
    dst=args.out.resolve()
    path=dst/filename
    if path.exists():
        raise FileExistsError(path)
    dst.mkdir(exist_ok=True,parents=True)
    source=unpack(args.textures.resolve(),dst/'scans')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.unit_settings.system='METRIC'
    sc.name=title
    sc['datum']=datum
    sc['edit']='显示一株的一个分档。各株在此文件中使用同一局部坐标原点。'
    layers=scan(source)
    paint=Paint(layers)
    for i,style in enumerate(styles):
        patch=folder(sc.collection,style.label)
        site=site_class(args.profiles/(style.name+'.npz'),layers,lee=True,verge=style)
        stone,leaves,grass,herbs=scatter(site)
        print('SITES',style.name,len(stone),len(leaves),len(grass),len(herbs))
        for lod in range(3):
            c=folder(patch,f'{style.label} · L{lod}')
            items=[site.bed(lod)]
            if lod<2:
                items.extend([gravel(site,stone,lod),litter(site,leaves,lod),
                              reed(site,grass,lod),reed(site,herbs,lod,True)])
            key=f'qy-{style.name}-soil-{lod}'
            for tag,mesh in zip(('表土','砾石','落羽','隙草','伴草'),items):
                mesh.finish(f'{style.label} · {tag} L{lod}',c,key,paint)
            if detail:
                for label,mesh in detail(site,lod,paint):
                    mesh.finish(f'{style.label} · {label} L{lod}',c,key,paint)
            if i or lod:
                c.hide_render=True
                layers3d=bpy.context.view_layer.layer_collection
                layers3d.children[patch.name].children[c.name].hide_viewport=True
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.region_3d.view_location=(0,0,.8)
            view.region_3d.view_distance=2.36
            view.shading.color_type='MATERIAL'
            view.shading.show_cavity=True
            view.overlay.show_floor=False
    clear_browser_history()
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True,relative_remap=False)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('textures',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--profiles',type=Path,default=here)
    build(parser.parse_args(sys.argv[sys.argv.index('--')+1:]))

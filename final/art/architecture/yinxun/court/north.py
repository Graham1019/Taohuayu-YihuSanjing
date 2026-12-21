"""Incremental north run from the installed fitted south hip. Never overwrite a master."""
from pathlib import Path
import sys,hashlib
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from fit import Local
from wing import wing
import bpy

# A fresh replay of the first fitted hip has a different compressed
# file hash. Check its complete work list and source stock in that case.
SOUTH='eb60427c47fad9c9cd1cb6f184a4b65e9600d8475057dbd07040360dc909d67a'
def south_only():
    sc=bpy.context.scene
    return (sc.get('east_bay_reference')==
            'b136b6340ef6c8452431151b0bd993ccd6d506c4de60c02c2d328e41567bd325'
            and sc.get('east_bay_done','').split()==
            'steps wood tiles wall returns south wire pins arcs courses grout cove cuts'.split()
            and all(len(bpy.data.objects['下檐 · 东瓦 · '+layer].data.polygons)==n
                    for layer,n in zip('MDF',(1251,756,843))))

def reattach():
    # The original mesh combines the wood rafters and the closed clay
    # ends. Keep that exact structure so that the UV tangent basis on
    # its undisturbed wood is identical after export.
    base=bpy.data.objects['下檐 · 东瓦 · M']
    seals=bpy.data.objects['东北翼 · 下檐 · 瓦当 · M']
    if base.data.color_attributes.get('wl_color') is not None:
        raise ValueError('Changed rafter colours')
    paint=base.data.color_attributes.new(name='wl_color',type='FLOAT_COLOR',domain='POINT')
    paint.data.foreach_set('color',[1.]*(len(base.data.vertices)*4))
    selects=bpy.context.selected_objects[:]
    active=bpy.context.view_layer.objects.active
    bpy.ops.object.select_all(action='DESELECT')
    base.select_set(True)
    seals.select_set(True)
    bpy.context.view_layer.objects.active=base
    bpy.ops.object.join()
    base.select_set(False)
    for ob in selects:ob.select_set(True)
    bpy.context.view_layer.objects.active=active
    bpy.context.view_layer.update()

def run(dest):
    src=Path(bpy.data.filepath)
    out=Path(dest)/src.name
    if out.exists():raise FileExistsError(out)
    if ('东南翼 · 下檐 · 筒瓦 · D' not in bpy.data.objects or
            any(ob.name.startswith('东北翼 · ') for ob in bpy.data.objects)):
        raise ValueError('Expected the fitted south hip alone')
    if hashlib.sha256(src.read_bytes()).hexdigest()!=SOUTH and not south_only():
        raise ValueError('Unexpected east stock')
    stock=Local(bpy.data.objects['下檐 · 东瓦 · M'])
    wing(stock,north=True)
    stock.finish()
    reattach()
    out.parent.mkdir(exist_ok=True,parents=True)
    from stamp import reset_browser_directory
    reset_browser_directory()
    bpy.context.preferences.filepaths.save_version=0
    if any(v.startswith('/') and not v.startswith('//') for v in bpy.utils.blend_paths(absolute=False)):
        raise ValueError('Unresolved nonportable path')
    bpy.ops.wm.save_as_mainfile(filepath=str(out.resolve()),compress=True,relative_remap=False)
if __name__=='__main__':
    run(sys.argv[sys.argv.index('--')+1])

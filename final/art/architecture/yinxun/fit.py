"""Apply selected east-bay fittings to an opened, versioned Blender master.

Pass -- NEW_DIRECTORY [groups ...] to Blender. Omitting groups installs the
remaining edits in the order below. To continue an edit, open its saved
master. Fitting never overwrites the saved file.
"""
import sys
from pathlib import Path
from hashlib import sha256

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path[:0]=[str(HERE),str(HERE.parent)]

import bpy
import stamp
import preview
from fitting import EastBay

BASE = 'b136b6340ef6c8452431151b0bd993ccd6d506c4de60c02c2d328e41567bd325'
EXTENSIONS = ('wall','returns','south','wire','pins')
ROOF_EDITS = ('arcs','courses')
STAIR_EDITS = ('grout','cove','cuts')
ALL = ('steps','wood','tiles')+EXTENSIONS+ROOF_EDITS+STAIR_EDITS

def run(destination,*groups):
    if (Path(destination)/"QuyuanPavilion.blend").exists():
        raise FileExistsError(destination)
    sc = bpy.context.scene
    path = Path(bpy.data.filepath)
    if not sc.get("east_bay_reference"):
        if sha256(path.read_bytes()).hexdigest() != BASE:
            raise ValueError('Use the recorded first-round master or an incremental fitted copy.')
        stamp.apply()
        preview.add_cameras()
        sc['east_bay_reference'] = BASE
    elif sc.get("east_bay_reference") != BASE:
        raise ValueError("Different pavilion history")
    previous = sc.get("east_bay_done","").split()
    update = list(groups) or [g for g in ALL if g not in previous]
    if (not update or set(update)-set(ALL) or set(previous).intersection(update)
            or len(set(update))!=len(update)):
        raise ValueError("Select only new components. Completed: "+str(previous))
    for index,key in enumerate(update):
        if key in EXTENSIONS and 'wood' not in previous+update[:index]:
            raise ValueError('Fit the east bay wood before extending it.')
        if key in ('south','pins') and 'returns' not in previous+update[:index]:
            raise ValueError('Fit the first pair of south leaves before the adjoining post or hardware.')
        if key in ROOF_EDITS and 'tiles' not in previous+update[:index]:
            raise ValueError('Fit the east tiles before adjusting the rolls or pans.')
        if key=='grout' and 'steps' not in previous+update[:index]:
            raise ValueError('Fit the dressed steps before pointing their joints.')
        if key=='cove' and 'grout' not in previous+update[:index]:
            raise ValueError('Finish the six beds before easing the return.')
        if key=='cuts' and 'cove' not in previous+update[:index]:
            raise ValueError('Shape the return before projecting its buried ends.')
        work = EastBay()
        __import__("east_"+key).apply(work)
        work.finish()
    sc["east_bay_done"] = ' '.join(previous+update)
    sc["east_bay_note"] = "东次间首层、东登级与下层东瓦。96 集合中可切换到 East.bay 等相机。匾额由程序单独挂接。"
    stamp.save(destination)


if __name__=='__main__':
    run(*sys.argv[sys.argv.index('--')+1:])

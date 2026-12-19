"""Isolate coarse canopy shadow filtering in the 15 Hz summer macro.

The three fixed windows have visible light changes in the unfiltered
viewer. Screen luminance includes parallax, wind and moving water. Compare
the same windows and simulation times. This is not a general flicker score.
"""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import sys
import numpy as np
from PIL import Image

import film
import pair
import retake

PATCHES=((143,1140,360),(150,540,840),(164,660,840))

def frames(out):
    lines=[]
    for i,(scene,season,t,eye,aim,fov) in enumerate(film.cuticle(15)):
        if scene=='summer-tip':
            values=' '.join('%.8f'%v for v in (*eye,*aim,fov))
            lines.append(f'm{i:04d} @ {season} 0 0 0 {t:.8f} {values} empty\n')
    assert len(lines)==60
    out.write_text(''.join(lines),encoding='utf8')

def measure(out,variant):
    records=[]
    for row in retake.read(out/variant/'stations.csv'):
        index=int(row['frame'][1:])
        with Image.open(out/variant/(row['frame']+'.png')) as im:
            assert im.size==(1920,1080)
            sample=np.asarray(im)
        for center,x,y in PATCHES:
            patch=sample[y:y+180,x:x+180].astype(np.float32)
            value=patch.mean(axis=(0,1))@[.2126,.7152,.0722]
            records.append(dict(variant=variant,center=center,x=x,y=y,index=index,
                                seconds=round(index/15.,6),luma=round(value,5)))
    for center,*_ in PATCHES:
        series=[r['luma'] for r in records if r['center']==center and abs(r['index']-center)<=2]
        assert len(series)==5
        print(variant,center,'maximum step %.3f/255'%np.max(np.abs(np.diff(series))))
    return records

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('exe',type=Path)
    cli.add_argument('out',type=Path)
    a=cli.parse_args()
    exe=a.exe.resolve()
    out=a.out.resolve()
    if exe.parent in out.parents or out.exists():
        raise FileExistsError('Use a new output directory outside the installed program')
    out.mkdir(parents=True)
    slate=out/'summer.txt'
    frames(slate)
    binary=out/'viewer'/exe.name
    shutil.copytree(exe.parent,binary.parent)
    path=binary.parent/'assets/shaders/westSurface.glsl'
    shader=path.read_text(encoding='utf8')
    sample='min(overstory(key,nl),'
    if shader.count(sample)!=1:
        raise ValueError('Check the shadow lookup in westSurface.glsl')
    env=os.environ.copy()
    for k in ('WL_DISTANCE_ONLY','WL_MATERIAL_RIG_DIR','WL_INSPECT'):env.pop(k,None)
    records=[]
    for variant in ['coarse','filtered']:
        source=shader.replace(sample,'min(key,') if variant=='coarse' else shader
        path.write_bytes(source.encode('utf8'))
        subprocess.run([sys.executable,retake.__file__,binary,out/variant,'--slate',slate],
                       env=env,check=True)
        records.extend(measure(out,variant))
    retake.save(out/'pairs.csv',pair.audit(out/'coarse',out/'filtered'))
    retake.save(out/'patches.csv',records)

if __name__=='__main__':
    main()

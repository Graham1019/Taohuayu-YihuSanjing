"""Measure run-to-run UV drift on live bevels across fresh Blender processes.

Only reads the masters. To compare to an earlier version, supply its folder
with --masters. Raw per-loop NumPy arrays stay in the scratch directory.
"""
import argparse
import csv
from pathlib import Path
import subprocess
import sys

import numpy as np


def snapshot(folder, masters):
    import bpy
    folder.mkdir()
    for path in masters:
        bpy.ops.wm.open_mainfile(filepath=str(path.resolve()))
        graph = bpy.context.evaluated_depsgraph_get()
        items = {}
        for obj in bpy.context.scene.objects:
            if 'wl_asset' not in obj or not any(m.type=='BEVEL' for m in obj.modifiers):
                continue
            mesh = obj.evaluated_get(graph).data
            data = mesh.uv_layers.active.data
            uv = np.empty(2*len(data), dtype=np.float32)
            data.foreach_get('uv',uv)
            assert len(uv)>0 and np.isfinite(uv).all(), (path,obj.name)
            items[obj.name] = uv
        assert items, path
        np.savez(folder/(path.stem+'.npz'), **items)


def vary(out, names, runs):
    rows, details = [], []
    for name in names:
        low, high = {}, {}
        for i in range(1, runs+1):
            with np.load(out/str(i)/(name+'.npz'),allow_pickle=False) as src:
                if i==1:
                    low = {k:src[k] for k in src.files}
                    high = {k:data.copy() for k,data in low.items()}
                    continue
                assert set(low)==set(src.files), name
                for k in low:
                    data = src[k]
                    assert data.shape==low[k].shape, (name,k)
                    np.minimum(low[k],data,out=low[k])
                    np.maximum(high[k],data,out=high[k])
        peak, changed = 0., 0
        for k in sorted(low):
            spread = high[k]-low[k]
            delta = float(spread.max())
            if delta>0:
                changed += 1
                peak = max(peak,delta)
                details.append([name,k,runs,np.count_nonzero(spread),delta])
        rows.append([name,runs,len(low),changed,peak])
    for path,header,data in [('repeat.csv','master loads bevel_objects varying max_abs_m',rows),
                             ('drift.csv','master object n changes max_m',details)]:
        with (out/path).open('w',encoding='utf-8',newline='') as f:
            writer=csv.writer(f,lineterminator='\n')
            writer.writerow(header.split())
            writer.writerows(data)
    print(len(rows),'masters',sum(r[2] for r in rows),'bevel objects',len(details),'varying')
    return len(details)


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out',type=Path)
    parser.add_argument('--runs',type=int,default=26)
    parser.add_argument('--masters',type=Path,default=Path(__file__).resolve().parent)
    parser.add_argument('--blender',default='/Applications/Blender.app/Contents/MacOS/Blender')
    a = parser.parse_args()
    masters = sorted(a.masters.resolve().glob('*.blend'))
    if not masters or a.runs<2:
        parser.error('Specify a folder with .blend files and at least two runs.')
    out = a.out.resolve()
    out.mkdir(parents=True,exist_ok=False)
    for i in range(1,a.runs+1):
        with (out/(str(i)+'.log')).open('wb') as log:
            subprocess.run([a.blender,'-t','1','-b','--python-exit-code','1','-P',
                            Path(__file__).resolve(),'--',out/str(i),*masters],
                           stdout=log,stderr=subprocess.STDOUT,check=True)
    if vary(out,[p.stem for p in masters],a.runs):
        raise SystemExit('Bevel UV drift detected. Review drift.csv')


if __name__=='__main__':
    if '--' in sys.argv:
        dest,*files = sys.argv[sys.argv.index('--')+1:]
        snapshot(Path(dest),list(map(Path,files)))
    else:
        run()

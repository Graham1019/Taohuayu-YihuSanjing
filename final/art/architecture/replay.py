"""Recapture the architecture plates from any compatible West Lake binary.

Pairing is optional. No archive captures or previous working paths are
required. A compatible pre-refinement build must still load its own assets.
"""
import argparse
from collections import defaultdict
import csv
from pathlib import Path
import subprocess
import sys

import compare

BASE=Path(__file__).resolve().parent
MANIFEST=BASE/'evidence/stations.csv'
RETAKE=BASE.parents[1]/'tools/studio/retake.py'


def select(args):
    with MANIFEST.open(encoding='utf-8-sig') as f:
        rows=[row for row in csv.DictReader(f)
              if args.stage in (None,row['stage']) and
              (not args.frames or row['frame'] in args.frames)]
    names={r['frame'] for r in rows}
    missing=set(args.frames)-names
    if not rows or missing or len(names)!=len(rows):
        raise ValueError(f'Unavailable, repeated or empty set of stations: {sorted(missing)}')
    groups=defaultdict(list)
    for row in rows:
        if row['slate'].split()[0]!=row['frame'] or row['quality']!='art':
            raise ValueError(row)
        groups[(row['stage'],row['width']+'x'+row['height'])].append(row)
    return groups


def shoot(exe,batch,slate,size,expected,root):
    subprocess.run([sys.executable,'-B',str(RETAKE),str(exe),str(batch),
                    '--slate',str(slate),'--size',size,'--trace'],check=True)
    actual=compare.captures(batch,root=root)
    for row in expected:
        frame=row['frame']
        if any(actual[frame][key]!=row[key] for key in ('slate','quality')):
            raise ValueError(frame)
        for key in compare.RECORD:
            if key in ('slate','quality'):
                continue
            if not abs(float(row[key])-float(actual[frame][key]))<=1e-5:
                raise ValueError((frame,key,row[key],actual[frame][key]))
    return actual


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('destination',type=Path)
    parser.add_argument('frames',nargs='*',help='Optional frame names from evidence/stations.csv')
    parser.add_argument('--stage',choices=('B4','B5'))
    parser.add_argument('--before',type=Path,help='First-round release executable')
    parser.add_argument('--plan',action='store_true',help='Only export camera slates')
    args=parser.parse_args()
    groups=select(args)
    root=args.destination.resolve()
    if root.exists() and any(root.iterdir()):
        parser.error('Use an empty directory to keep older survey evidence intact')
    root.mkdir(exist_ok=True,parents=True)
    pairs=[]
    for (stage,size),plate in groups.items():
        setname=stage+'-'+size
        slate=root/(setname+'.txt')
        slate.write_text(''.join(row['slate']+'\n' for row in plate),encoding='utf-8')
        if args.plan:
            continue
        after=shoot(args.exe,root/'after'/setname,slate,size,plate,root)
        if args.before:
            before=shoot(args.before,root/'before'/setname,slate,size,plate,root)
            pairs.extend(compare.rows(stage,before,after,root=root))
    if pairs:
        compare.write(root/'paired.csv',sorted(pairs,key=lambda r:(r['stage'],r['frame'])))
    print(sum(len(p) for p in groups.values()),'stations in',len(groups),'batches')


if __name__=='__main__':
    main()

"""Cross-check the camera index without any build directory or archive images.

Only compare pass digests *between* two runs on the same machine. Archived
driver output is historical data and may differ from a fresh execution.
"""
import argparse
from collections import Counter
import csv
from math import isfinite
from pathlib import Path
import re

A = Path(__file__).resolve().parents[1]
EVIDENCE = A / 'evidence'


def check(condition, *why):
    if not condition:
        raise ValueError(why)


def read(path):
    with path.open(encoding='utf-8-sig') as source:
        return list(csv.DictReader(source))


def validate_cameras():
    all_rows = read(EVIDENCE / 'stations.csv')
    registered = {r['frame']: r for r in read(A.parent / 'survey/baseline.csv')}
    check(len({r['frame'].casefold() for r in all_rows}) == len(all_rows), 'Station collision')
    stages = Counter((r['stage'], r['study']) for r in all_rows)
    check(stages == {('B4','0'):162, ('B4','1'):62, ('B5','0'):198, ('B5','1'):109}, stages)
    authored = set()
    register = Counter()
    for row in all_rows:
        name, slate = row['frame'], row['slate']
        check(slate.split()[0] == name and 'empty' in slate.split(), name, 'slate')
        check(row['quality']=='art' and 0 < float(row['near']) < float(row['far']), name)
        check(0 < float(row['fov_y']) < 180, name)
        check(all(isfinite(float(row['eye_'+c])) for c in 'xyz'), name)
        check(abs(sum(float(row['dir_'+c])**2 for c in 'xyz') - 1.) < 1e-5, name, 'direction')
        for label in ('before', 'after'):
            check(re.fullmatch('[a-f0-9]{64}', row[label+'_sha256']), name, label)
            check(Path(row[label+'_path']).name == name+'.png', name, label)
            check(int(row[label+'_draws'])>0 and int(row[label+'_triangles'])>0, name, label)
        if name in registered:
            old = registered[name]
            check(slate==old['input'] and row['width']==old['width'] and row['height']==old['height'],
                  name, 'registered shot')
            register[row['stage']]+=1
        elif row['stage']=='B5':
            authored.add(slate)
    check(register=={'B4':30,'B5':62}, register)
    extra, angles = [], []
    for path in (A/'angles').glob('*.txt'):
        output = extra if path.name=='upper-check.txt' else angles
        output.extend(s for s in path.read_text(encoding='utf-8').splitlines() if s and not s.startswith('#'))
    check(len(angles)==len(authored)==245 and set(angles)==authored, 'B5 slates', authored^set(angles))
    check(len(extra)==len(set(extra))==14 and not set(extra).intersection(authored), 'LF supplementary slates')
    print('531 indexed pairs, 92 registered, 245 authored B5 slates, 14 supplementary LF slates')
    return set(registered) | {r['frame'] for r in all_rows}


def channels(path):
    rows = read(path)
    indexed = {(r['frame'],r['channel']):r for r in rows}
    check(len(indexed)==len(rows)==56, path, 'frame/channel coverage')
    return indexed


def compare_shadows(names, control, treatment):
    old, new = channels(control), channels(treatment)
    low = {'K1A1575','O03','peak-J','peak-J-clay','JY-water-day','JY-water-clay'}
    hills = {'hip-'+view+suffix for view in ('back','front','over') for suffix in ('','-clay')}
    frames = low | hills | {'JY-hip-wet','JY-hip-snow'}
    passes = {'near','mirror','main','far'}
    check(frames <= names, frames-names)
    check(old.keys()==new.keys()=={(f,p) for f in frames for p in passes}, 'frame/channel names')
    for key,a in old.items():
        name,channel = key
        b = new[key]
        check(a['batch']==b['batch'] and a['size']==b['size'], name, channel, 'output size')
        if name in low:
            check(a==b, name, channel, 'lowland pass changed', a, b)
        if name in hills:
            before, after = int(a['samples_passed']), int(b['samples_passed'])
            if channel=='near':
                check(before==0 and after>0, name, 'near shadow', before, after)
            if channel=='far':
                check(after>0, name, 'far shadow', after)
            if channel=='main':
                check(before==after and before>0, name, 'main coverage', before, after)
    for frame in ('K1A1575','O03','JY-water-day'):
        check(int(new[frame,'mirror']['samples_passed'])>0, frame, 'mirror')
    print('14 frames x 4 passes, 6 lowland frames unchanged, 6 matched summit shadows recovered')


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--channels', nargs=2, type=Path, metavar=('SEA_CSV','TERRAIN_CSV'),
                        default=[EVIDENCE/'channels.csv',EVIDENCE/'channels-fixed.csv'])
    options = parser.parse_args()
    compare_shadows(validate_cameras(), *options.channels)

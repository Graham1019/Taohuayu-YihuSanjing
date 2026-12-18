"""Verify additional matched OpenGL frames, daylight coverage and cap submissions.

Run after pairs.py. Provide one folder with roof-before / roof-final, land-before /
land-final, states-baseline / states-final, lens-control / lens-final, qy-final /
qy-distance and B5-final (with size-suffixed slates).
"""
import argparse
import csv
from pathlib import Path

from captures import manifest, rows, MATCH
from pairs import details, folders


def save(path,data):
    with path.open('w', encoding='utf-8', newline='') as f:
        w = csv.DictWriter(f, list(data[0]), lineterminator='\n')
        w.writeheader()
        w.writerows(data)


def validate(root, out):
    out.mkdir(exist_ok=True, parents=True)
    base = folders(root/'B5-final')
    reference = manifest(base)
    live = {r['binary'] for r in reference.values()}
    current = base + [root/'qy-final', root/'qy-distance']
    report, control = [], []
    lens = []
    for old, new, count in [
        ('roof-before', 'roof-final', 48), ('land-before', 'land-final', 24),
        ('states-baseline', 'states-final', 18), ('lens-control', 'lens-final', 12)
    ]:
        before, after = manifest([root/old]), manifest([root/new])
        is_control = new == 'lens-final'
        assert len(after) == count and set(after) == set(before)
        current.append(root/new)
        if is_control:
            current.append(root/old)
        details([root/old], is_control, control)
        trace = details([root/new], True, lens if is_control else None)
        for frame, b in after.items():
            a = before[frame]
            assert (a['binary'] == b['binary']) == is_control
            for k in MATCH:
                assert a[k] == b[k], (new, frame, k, a[k], b[k])
            used = []
            for label, layers in sorted(trace[frame].items()):
                flags = ''.join(x['submitted'] for x in layers)
                if '1' in flags:
                    used.append(label.removeprefix('bridge.')+'='+flags)
            assert used, frame
            report.append(dict(frame=frame, before=old, after=new,
                               size=b['width']+'x'+b['height'], submitted=' '.join(used),
                               draws_pre=a['draws'], draws_post=b['draws'],
                               triangles_pre=a['triangles'], triangles_post=b['triangles'],
                               sha_pre=a['sha256'], sha_post=b['sha256']))
    lighting, slates = [], []
    for rootdir in current:
        full = manifest([rootdir])
        assert {r['binary'] for r in full.values()} == live, rootdir
        if rootdir.name not in ('qy-distance','lens-control'):
            for r in full.values():
                slates.append(dict(group=rootdir.name, frame=r['frame'],
                                   size=r['width']+'x'+r['height'], input=r['slate']))
        seen = set()
        for folder in sorted(rootdir.glob('*x*-*')):
            if not folder.is_dir():
                continue
            log = (folder/'survey.log').read_text().splitlines()
            line, = (v for v in log if v.startswith('West Lake daylight blocks '))
            data = rows(folder/'stations.csv')
            _, _, _, _, blocks, _, size, _, samples = line.split()
            used, total = blocks.split('/')
            assert used == total == size and int(samples) >= 1, folder
            for r in data:
                frame = r['frame']
                assert frame not in seen
                seen.add(frame)
                assert all(r[k] == full[frame][k] for k in r), (folder, frame)
            assert any('GL_errors=0' in v for v in log), folder
            lighting.append(dict(slate=rootdir.name, batch=folder.name, frames=len(data),
                                 used=used, total=total, samples=samples, GL_errors=0,
                                 binary=next(iter(live))))
        assert seen == set(full)
    assert sum(r['frames'] for r in lighting) == 420
    assert len(slates)==len({r['frame'] for r in slates})==398
    save(out/'views.csv', slates)
    caps = {}
    for run, records in [('distance', control), ('lens', lens), ('approach', rows(out/'instances.csv'))]:
        for row in records:
            name = row['frame']
            if '-clay' in name:
                continue
            bridge = row['bridge'].split('.')[1]
            if not (name.startswith(('lens-'+bridge+'-', 'cap-'+bridge+'-'))
                    or name in (bridge+'-front', 'side-'+bridge)):
                continue
            part = {'58': 'cd', '23': 'cf'}[row['far']]
            k = (name, run, row['pass'])
            item = caps.setdefault(k, dict(frame=name, mode=run, render_pass=row['pass'],
                                           total=row['total']))
            assert part+'_drawn' not in item
            for initial, final in [('selected','selected'), ('submitted','drawn'), ('triangles','triangles')]:
                item[part+'_'+final] = row[initial]
    for frame in [v['frame'] for v in report if v['after']=='lens-final']:
        before = caps[frame, 'distance', '2']
        after = caps[frame, 'lens', '2']
        assert int(before['cd_drawn']) == int(before['cf_drawn']) == 0
        assert int(after['cd_drawn']) > 0 and (int(after['cf_drawn']) > 0) == frame.endswith('-69')
    save(out/'extra.csv', report)
    save(out/'lighting.csv', lighting)
    save(out/'lenses.csv', list(caps.values()))
    print(len(report), 'additional pairs including controls,', len(caps),
          'cap records,', len(lighting), 'fully lit GL passes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    validate(args.root, args.out)

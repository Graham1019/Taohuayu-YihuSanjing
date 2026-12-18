"""Summarize bank_probe CSV data for review. This never creates or changes images.

python3 final/art/botany/checks.py path/to/probe path/to/new/report [--baseline path/to/B0]
"""
import argparse
import csv
from collections import defaultdict
import json
from pathlib import Path
from statistics import median

HERE = Path(__file__).resolve().parent
POND = 'K1A1558 K1A1566 K1A1575 O02 T02 quyuan quyuan-lotus'.split()


def read(path):
    with path.open(encoding='utf-8-sig') as stream:
        yield from csv.DictReader(stream)


def report(path, header, rows):
    with path.open('x', encoding='utf8') as stream:
        out = csv.writer(stream, lineterminator='\n')
        out.writerow(header.split())
        for record in rows:
            out.writerow(record)


def shelf(path, subset):
    # Identify each evaluated mesh from its five-stage geometry signature,
    # independent of the order of all other groups in the running application.
    profiles = {}
    for first in sorted((HERE.parent/'audit/botany').glob('*-0.json')):
        src = json.loads(first.read_text())
        if src['source'] not in subset:
            continue
        name = first.stem[:-2]
        cells = []
        for index in range(5):
            record = json.loads(first.with_name(f'{name}-{index}.json').read_text())
            for defect in ['uv_flat', 'uv_repaired', 'coincident_triangles', 'opposed_normals',
                           'degenerate_rejected']:
                if record[defect]:
                    raise ValueError(f'{record["id"]}: {defect}')
            cells.append((record['vertex_count'], record['triangles']))
        sig = tuple(cells)
        if sig in profiles:
            raise ValueError(f'{name}: ambiguous signature')
        profiles[sig] = name
    items = defaultdict(list)
    for g in read(path/'groups.csv'):
        items[g['group']].append(g)
    names = {}
    for group, rows in items.items():
        sig = tuple((int(r['verts']), int(r['tris'])) for r in rows)
        if sig not in profiles:
            continue
        # Small grass groups share exactly the same WLM, with shorter
        # ranges at pedestrian level. Check both uses independently.
        names[group] = profiles[sig]
        for level, row in enumerate(rows):
            if int(row['lod']) != level or int(row['degenerate']) + int(row['wrong_organ']):
                raise ValueError(f'{names[group]} rejected on level {level}')
    missing=set(profiles.values())-set(names.values())
    if missing or not names:
        raise ValueError(f'Unmatched prototype(s): {sorted(missing)}')
    return names, items


def movement(data, names):
    grouped = defaultdict(list)
    for r in read(data/'sway.csv'):
        if r['group'] in names:
            grouped[int(r['kind']), int(r['season'])].append(r)
    if not grouped:
        raise ValueError('No deformations recorded')
    for key, rows in sorted(grouped.items()):
        total, shown, moving, toggled = (sum(int(r[field]) for r in rows)
                                         for field in ('total', 'shown', 'moving', 'toggled'))
        peak, base = (max(float(r[field]) for r in rows) for field in ('peak_m', 'base_m'))
        margin = min((float(r['margin_m']) for r in rows if int(r['shown'])), default=None)
        root = max(float(r.get('attachment_m', r['base_m'])) for r in rows)
        if toggled or (margin is not None and margin < 0) or (key[0] in [15, 32] and root > .0001):
            raise ValueError(f'Vertex motion outside expected limits on family {key}')
        yield *key, len(rows), total, shown, moving, toggled, peak, base, margin


def support(data, names, items):
    tested = defaultdict(list)
    for r in read(data/'support.csv'):
        if r['group'] in names:
            tested[r['group']].append(r)
    for group, name in names.items():
        if items[group][0]['kinds'].strip() != '15':
            continue
        rows = tested[group]
        instances = int(items[group][0]['n'])
        if len(set((x['index'],x['lod']) for x in rows)) != 5 * instances:
            raise ValueError(f'{name}: missing stone samples')
        for r in rows:
            level = items[group][int(r['lod'])]
            if (r['casts'] != '1' or r['shelter'] != '1' or int(r['tangents']) != int(level['verts'])
                    or float(r['min_gap_m']) > .0 or float(r['max_gap_m']) < .0):
                raise ValueError(f'{name} {r["index"]}: check stone contact or receiving material')
        yield (name, instances, len(rows), max(float(r['min_gap_m']) for r in rows),
               min(float(r['max_gap_m']) for r in rows), min(float(r['reach']) for r in rows))


def pond(steps):
    for frame in POND:
        for stage, survey in steps:
            columns = list(read(survey/(frame+'-columns.csv')))
            occupied = [r for r in columns if int(r['pond_pixels'])]
            tops = sorted(int(r['top_pond']) for r in occupied)
            height = median(int(r['pond_pixels']) for r in occupied)
            totals = [sum(int(r[k]) for r in columns) for k in
                      ('pond_pixels', 'stalk_pixels', 'spent_blade_pixels', 'green_blade_pixels')]
            yield (frame, stage, len(columns), len(occupied), median(tops),
                   tops[9*len(tops)//10] - tops[len(tops)//10], height, *totals)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('probe', type=Path)
    cli.add_argument('dest', type=Path)
    cli.add_argument('--baseline', type=Path)
    cli.add_argument('--stage', default='verified', help='name for the new column sample')
    args = cli.parse_args()
    names, groups = shelf(args.probe, {'Grove.blend', 'Bank.blend', 'Marsh.blend'})
    args.dest.mkdir(parents=True, exist_ok=False)
    records = ((name, groups[k][0]['n'], *(g['tris'] for g in groups[k])) for k,name in names.items())
    report(args.dest/'specimens.csv', 'source instances L0 L1 L2 L3 L4', records)
    report(args.dest/'contact.csv', 'source instances lod_samples max_lower_m min_upper_m lens_reach_m',
           support(args.probe, names, groups))
    report(args.dest/'motion.csv',
           'kind season roots samples shown moving toggled peak_m below_origin_peak_m min_margin_m',
           movement(args.probe, names))
    steps = [('B0', args.baseline)] if args.baseline else []
    report(args.dest/'pond.csv',
           'frame stage width occupied_x y50 y90_minus_y10 hits50 pond_pixels stalk spent green',
           pond(steps + [(args.stage, args.probe)]))


if __name__ == '__main__':
    main()

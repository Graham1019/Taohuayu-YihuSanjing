"""Round-trip a small cross-renderer survey without changing the art plate sizes.

The 960x540 frames are for driver comparisons only. In particular, the
K1A1566 reference composition is 1840x1380 in the visual acceptance set.
Run 'plan', give the resulting slate to both native viewers, then 'compare'.
"""
import argparse
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
import retake

keys = """K1A1566 quyuan-fir side back2 frond blade-top root lee-shore
green-spring lee-winter finger-shower quyuan-walk bay step handle plaque
tile tea-rake lee-night finger-green ground-eye roundel shaft stone-cut
privet-light fork-turn north-lip screen-dusk arch-view row-over ridge-bank hollow-right
low-arm inlet quay-crown quay-fan west-low wire-right
roundel-wet tea-join-wet glide-east-wet lip-tea-wet
twin-edge twin-fork curtain-gap curtain-side tip-crown return-quarter tea-w-slant tea-e-join
title-night title-wet hall-dawn hall-lantern""".split()
submission = {'draws', 'instances', 'triangles'}


def plan(target):
    base = retake.read(retake.source / 'baseline.csv')
    lines = {row['frame']: row['input'] for row in base}
    for row in (here / 'stations.txt').read_text().splitlines():
        if row.strip() and not row.lstrip().startswith('#'):
            lines[row.split()[0]] = row
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(''.join(lines[k] + '\n' for k in keys), encoding='utf-8')


def stations(folder):
    rows = retake.read(folder / 'stations.csv')
    if [r['frame'] for r in rows] != keys:
        raise ValueError(f'Unexpected station set in {folder}')
    return rows


def camera(a, b, quality):
    if a.keys() != b.keys():
        raise ValueError('Station format differs')
    if (a['quality'], a['width'], a['height']) != (quality, '960', '540'):
        raise ValueError('Unexpected mode or resolution')
    for k in a.keys() - submission:
        if a[k] == b[k]:
            continue
        # Account for small differences in normalized vectors across CPU builds.
        if k.startswith(('dir_', 'sun_')) and abs(float(a[k]) - float(b[k])) < 1.e-5:
            continue
        raise ValueError(f"Camera mismatch in {a['frame']}, {k} ({a[k]}, {b[k]})")


def compare(args):
    import numpy as np
    from PIL import Image

    def read(p):
        with Image.open(p) as frame:
            if frame.size != (960, 540) or frame.mode != 'RGB':
                raise ValueError(f'Unexpected image {p}')
            return np.asarray(frame, dtype=np.int16)

    rows = []
    for mode, quality in [('art', 'art'), ('eco', 'balanced')]:
        ref, test = args.first / mode, args.second / mode
        for a, b in zip(stations(ref), stations(test), strict=True):
            camera(a, b, quality)
            name = a['frame'] + '.ppm'
            delta = np.abs(read(ref / name) - read(test / name))
            blocks = delta.mean(axis=2).reshape(27, 20, 48, 20).mean(axis=(1, 3))
            y, x = np.unravel_index(blocks.argmax(), blocks.shape)
            row = dict(frame=a['frame'], mode=mode, mae=round(float(delta.mean()), 6),
                       p99=float(np.quantile(delta, .99)), max_channel=int(delta.max()),
                       pixels_over20=int((delta.max(axis=2) > 20).sum()),
                       worst_20x20=round(float(blocks.max()), 6), x=int(x)*20, y=int(y)*20)
            for label, station, source in [('a', a, ref), ('b', b, test)]:
                row[label+'_sha256'] = retake.sha(source / name)
                for key in sorted(submission):
                    row[label+'_'+key] = station[key]
            rows.append(row)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    retake.save(args.output, rows)
    for metric in ('mae', 'pixels_over20', 'worst_20x20'):
        top = sorted(rows, key=lambda r: -r[metric])[:4]
        print(metric, [(r['mode'], r['frame'], r[metric]) for r in top])


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    mode = cli.add_subparsers(dest='action', required=True)
    mode.add_parser('plan').add_argument('slate', type=Path)
    check = mode.add_parser('compare')
    for field in ('first', 'second', 'output'):
        check.add_argument(field, type=Path)
    a = cli.parse_args()
    if a.action == 'plan':
        plan(a.slate)
    else:
        compare(a)

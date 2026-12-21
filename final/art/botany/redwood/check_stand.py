"""Compare Grove stems, signed tangents and the six five-level stand exports.

Use the regular redwood silhouette estimator for optional fixed-camera masks.
Run from the project root. The default invocation reads the installed assets.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image

import measure

# Preserve the Copper pivot, rotation, scale, pigment and seasonal phase.
PLANTS = {
    'qy-arch': ((-1696.76099, 1.02502024, -903.77002), .243, 1.341, .439, .32191497087),
    'qy-ridge': ((-1733.18604, .60137540, -908.25702), -2.916, 1.362, .93, .14968210459),
    'qy-hollow': ((-1728.5, .99488014, -907.5), 1.461, 1.197, .538, .74109572172),
    'qy-brink': ((-1726.22998, 1.00473523, -909.), 2.881, 1.214, .519, .24927347898),
    'qy-fork': ((-1724.25, .96382159, -899.75), 2.823, 1.014, .323, .1178352833),
    'qy-bent': ((-1727.5, .65921938, -894.25), .432, 1.044, .394, .4971001744),
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def diameter(trunk, scale):
    """Circumference / pi on a horizontal plane 1.30 m above the model pivot."""
    h = 1.30 / scale
    a = trunk['p'].astype(float)
    b = np.roll(a, 1, axis=1)
    crossing = (a[:, :, 1] >= h) != (b[:, :, 1] >= h)
    u, v = a[crossing], b[crossing]
    section = u + (v-u) * ((h-u[:, 1]) / (v[:, 1]-u[:, 1]))[:, None]
    edges = section.reshape(-1, 2, 3)
    return scale * np.linalg.norm(edges[:, 1]-edges[:, 0], axis=1).sum() / math.pi


def check_part(t, old, level, name):
    count = (2834, 2834, 2834, 299, 152)[level]
    mantle = (2448, 2448, 2448, 286, 144)[level]
    trunk = t[:count]
    original = old[old[:, 0]['k'] == 32][:count]
    for field in ('p', 'n', 'c', 'k'):
        if trunk[field].tobytes() != original[field].tobytes():
            raise ValueError(f'{name} changed trunk attribute {field}')
    if trunk[mantle:].tobytes() != original[mantle:].tobytes():
        raise ValueError(f'{name} changed knot or cap')
    offset = trunk[:mantle]['part'] - 2. - original[:mantle]['part']
    tangents = trunk[:mantle]['t']
    if np.max(abs(offset)) > .000001 or np.any(tangents[:, :, 3] != -127):
        raise ValueError(f'{name} invalid mantle identifier or tangent sign')
    return trunk


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('output', type=Path)
    cli.add_argument('--assets', type=Path, default=Path('final/assets'))
    cli.add_argument('--audit', type=Path, default=Path('final/art/audit'))
    cli.add_argument('--grove', type=Path, default=Path('final/assets/studio/botany'))
    cli.add_argument('--source', type=Path, default=Path(__file__).with_name('WestStand.blend'))
    cli.add_argument('--fork', type=Path, default=Path(__file__).with_name('WestFork.blend'))
    cli.add_argument('--stations', type=Path, nargs='+', help='1566 and 1575 station tables')
    args = cli.parse_args()
    args.output.mkdir(parents=True)
    main_hash, fork_hash = sha(args.source), sha(args.fork)
    measure.LOCATIONS.update(PLANTS)
    alpha = np.asarray(Image.open(measure.HERE / 'feather.png'))[::-1, :, 3].copy()
    rows = []
    for key, (_, _, scale, _, _) in PLANTS.items():
        source_hash = fork_hash if key in ('qy-fork', 'qy-bent') else main_hash
        cohort = {'qy-arch': 'bronze', 'qy-bent': 'bronze', 'qy-fork': 'twin-spire'}.get(key, 'spire')
        trees = []
        for level, ref_level in enumerate((0, 0, 0, 2, 3)):
            tag = f'{key}-{level}'
            asset = args.assets / 'studio' / 'botany' / (tag + '.wlm')
            audit = json.loads((args.audit / 'botany' / (tag + '.json')).read_text())
            if audit['source_sha256'] != source_hash or audit['sha256'] != sha(asset):
                raise ValueError(f'{tag} does not match the master and audit')
            problems = ('coincident_triangles', 'degenerate_rejected', 'opposed_normals',
                        'uv_flat', 'uv_repaired', 'mirrored_objects')
            if any(audit[k] for k in problems):
                raise ValueError(f'{tag} check topology and UV audit')
            old = measure.mesh(args.grove / f'{cohort}-{ref_level}.wlm')
            t = measure.mesh(asset)
            trunk = check_part(t, old, level, tag)
            rows.append([key, level, len(t), len(trunk), round(diameter(trunk, scale), 5),
                         round(float(t['p'][:, :, 1].max()) * scale, 4)])
            trees.append(t)
        if args.stations:
            camera = 'K1A1566' if key == 'qy-arch' else 'K1A1575'
            dest = args.output / key
            dest.mkdir()
            opts = argparse.Namespace(dest=dest, model=key, frames=[camera], stations=args.stations)
            measure.snapshots(opts, alpha, trees, [])
    measure.save(args.output / 'shafts.csv', 'tree,lod,triangles,trunk_triangles,diameter_m,height_m', rows)


if __name__ == '__main__':
    main()

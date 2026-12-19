"""Measure L3 to L2 changes on the two Quyuan trees in public engine frames.

Each argument is a film.py --bank-light --fps 15 --width 1920 capture folder
containing stations.csv and frames/mNNNN.ppm.
No reference photograph, external imaging library or game data is opened.
"""
import argparse
import csv
from math import radians, tan
from pathlib import Path
import sys

import numpy as np

# Engine (east, height, south) in metres. Use a plane at the visible crown's
# depth. It approximates motion through the volume without tracking leaves.
ROOTS = {
    'east': (-1659.6710205, .82607614994, -888.61297607),
    'west': (-1669.5789795, .69705075026, -888.98101807),
}
EVENTS = {'east': 140, 'west': 152}
WIDTH, HEIGHT = 1920, 1080
ORIGIN = np.array([(WIDTH - 1) / 2, (HEIGHT - 1) / 2])
LUMA = np.array([.2126, .7152, .0722])


def read_frame(directory, frame):
    """Read the renderer's binary P6 snapshots, before video compression."""
    with (directory / 'frames' / f'm{frame:04}.ppm').open('rb') as stream:
        header = []
        while len(header) < 4:
            line = stream.readline()
            if not line:
                break
            header.extend(line.partition(b'#')[0].split())
        if header != [b'P6', str(WIDTH).encode(), str(HEIGHT).encode(), b'255']:
            raise ValueError('Expected an uncompressed 1920 x 1080 P6 snapshot')
        rgb = np.frombuffer(stream.read(), np.uint8)
        if rgb.size != HEIGHT * WIDTH * 3:
            raise ValueError('Invalid PPM payload')
        return rgb.reshape(HEIGHT, WIDTH, 3).astype(np.float32)


def pose(row):
    if int(row['width']) != WIDTH or int(row['height']) != HEIGHT:
        raise ValueError('Measure the native 1920 x 1080 frame')
    eye = np.array([float(row['eye_' + c]) for c in 'xyz'])
    axis = np.array([float(row['dir_' + c]) for c in 'xyz'])
    right = np.cross(axis, [0., 1., 0.])
    right /= np.linalg.norm(right)
    down = np.cross(axis, right)
    focal = (HEIGHT * .5) / tan(radians(.5 * float(row['fov_y'])))
    return eye, np.array([right, down, axis]), focal


def project(camera, world):
    eye, basis, focal = camera
    local = (world - eye) @ basis.T
    if np.any(local[..., 2] <= 0):
        raise ValueError('Crown is behind the camera')
    return local[..., :2] * focal / local[..., 2:] + ORIGIN


def bilinear(image, pixel):
    ij = np.floor(pixel).astype(int)
    x, y = ij[..., 0], ij[..., 1]
    if x.min() < 0 or y.min() < 0 or x.max() + 1 >= WIDTH or y.max() + 1 >= HEIGHT:
        raise ValueError('Reprojected sample outside the preceding frame')
    u, v = np.moveaxis(pixel - ij, 2, 0)
    u, v = u[..., None], v[..., None]
    return ((1. - u) * image[y, x] + u * image[y, x + 1]) * (1 - v) + (
        (1. - u) * image[y + 1, x] + u * image[y + 1, x + 1]) * v


def measure(tree, this, preceding, current_rgb, previous_rgb):
    """Use a 176 by 136 window centred 5.5 m above the planted root."""
    point = np.array(ROOTS[tree], np.float32).astype(float) + [0., 5.5, 0.]
    x0, y0 = np.rint(project(this, point)).astype(int)
    if x0 < 88 or x0 + 88 > WIDTH or y0 < 68 or y0 + 68 > HEIGHT:
        raise ValueError('Crown window outside the current frame')
    px, py = np.meshgrid(np.arange(x0 - 88, x0 + 88), np.arange(y0 - 68, y0 + 68))
    xy = np.stack((px, py), axis=-1)
    eye, basis, focal = this
    rays = basis[2] + ((xy - ORIGIN) / focal) @ basis[:2]
    plane = eye + np.dot(basis[2], point - eye) * rays
    previous = project(preceding, plane)
    a = current_rgb[py, px] @ LUMA
    b = bilinear(previous_rgb, previous) @ LUMA

    def blocks(v):
        return v.reshape(34, 4, 44, 4).mean(axis=(1, 3))

    delta = np.abs(a - b)
    return (x0, y0, round(float(delta.mean()), 3), int((delta > 32.).sum()),
            round(float(np.abs(blocks(a) - blocks(b)).mean()), 3))


def run(directory, context, writer, run_id):
    with (directory / 'stations.csv').open(encoding='utf-8-sig', newline='') as f:
        rows = {row['frame']: row for row in csv.DictReader(f)}
    for tree, center in EVENTS.items():
        start, stop = center - context, center + context
        for frame in range(start - 1, stop + 1):
            row = rows.get(f'm{frame:04}')
            expected = 14.37 + (frame - 120) / 15
            if (not row or row.get('shot') != 'bank-toward' or
                    abs(float(row['sim_s']) - expected) > 1e-4 or
                    abs(float(row['fov_y']) - 47.) > 1e-4):
                raise ValueError('Expected film.py --bank-light --fps 15 --width 1920')
        last = read_frame(directory, start - 1)
        for frame in range(start, stop + 1):
            a = pose(rows[f'm{frame:04}'])
            b = pose(rows[f'm{frame - 1:04}'])
            rgb = read_frame(directory, frame)
            writer.writerow([run_id, tree, frame, *measure(tree, a, b, rgb, last)])
            last = rgb


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', nargs='+', type=Path)
    parser.add_argument('--context', type=int, choices=range(0, 16), default=2,
                        help='Frames on each side of the two cuts')
    args = parser.parse_args()
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(['run', 'tree', 'frame', 'center_x', 'center_y', 'mae', 'over_32', 'block_mae'])
    for i, directory in enumerate(args.captures, start=1):
        run(directory, args.context, out, i)


if __name__ == '__main__':
    main()

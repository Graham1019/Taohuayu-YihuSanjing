"""Rebuild only the three east plaque cells from the actual cooked gilt mesh."""
import argparse
from pathlib import Path
import struct
import zlib

from PIL import Image, ImageDraw


def imprint(atlas, board):
    # WLM1 positions are local reader-right, up, out in metres. The shader
    # projects each third of the black ground into a separate 128 px cell.
    raw = board.read_bytes()
    magic, stride, vertices, count, crc = struct.unpack_from('<4sIIII', raw)
    if (magic != b'WLM1' or stride != 40 or count % 3 or
            len(raw) != 44 + stride*vertices + 4*count or zlib.crc32(raw[44:]) != crc):
        raise ValueError('invalid garden board WLM')
    points = [struct.unpack_from('<ff24xf', raw, 44 + stride*i) for i in range(vertices)]
    scale = 16
    size = 128*scale
    canvas = [Image.new('L', (size, size)) for _ in range(3)]
    pens = [ImageDraw.Draw(cell) for cell in canvas]
    for ids in struct.iter_unpack('<III', raw[44 + stride*vertices:]):
        if points[ids[0]][2] not in (531, 534):
            continue
        corners = []
        for index in ids:
            x, y, part = points[index]
            t = (.5 - x/1.787)*3.
            cell = int(t)
            u = 1. + cell - t
            v = .5 - y/.456
            if not (0 <= cell < 3 and 0. < u < 1. and 0. < v < 1. and part in (531, 534)):
                raise ValueError('stroke falls outside a plaque cell')
            corners.append((cell, (int(u*size), int(v*size))))
        if any(index != cell for index, _ in corners):
            raise ValueError('stroke crosses a plaque cell')
        pens[cell].polygon([xy for _, xy in corners], fill=255)
    if atlas.mode != 'L' or atlas.size != (1024, 3072):
        raise ValueError('unexpected plaque map')
    for i, cell in enumerate(canvas):
        if not cell.getbbox():
            raise ValueError('missing east character')
        atlas.paste(cell.resize((128, 128), Image.Resampling.BOX), (512 + 128*i, 1536))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('source', 'board', 'output'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    with Image.open(args.source) as image:
        imprint(image, args.board)
        image.save(args.output, optimize=True)

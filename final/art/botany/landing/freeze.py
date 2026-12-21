"""Freeze rootbed.cpp's signed millimetre survey without recomputing the bank."""
from pathlib import Path
import argparse
import numpy as np

def freeze(grid, output):
    header = "east_cm,south_cm,soil_mm,buttress_mm,stone_mm,bank_mm,path_mm,walk_mm"
    with grid.open(encoding="utf-8") as source:
        if source.readline().strip() != header:
            raise ValueError("Unexpected survey channels")
        data = np.loadtxt(source, delimiter=",", dtype=np.int32).reshape(361, 361, 8)
    j, i = np.indices((361, 361))
    if not ((data[:, :, 0] == i-180).all() and (data[:, :, 1] == j-180).all()):
        raise ValueError("Expected east, south in order at 1 cm")
    mm = data[:, :, 2:]
    if np.max(np.abs(mm)) > 32767:
        raise ValueError("Out of range for signed 16-bit millimetres")
    with output.open("xb") as out:
        np.savez_compressed(out, millimetres=mm.astype("<i2"))

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("grid", type=Path)
    p.add_argument("output", type=Path)
    args = p.parse_args()
    freeze(args.grid, args.output)

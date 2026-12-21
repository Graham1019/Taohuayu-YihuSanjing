"""Vegetation-only projection at surveyed camera poses, with the real position kernel.

Build orchard first. This does not invoke Blender or create any viewer pictures.
It reports unoccluded areas and ID changes for triage. Consult the GL captures
for actual visibility through architecture, water, alpha filtering and shadows.
"""
from pathlib import Path
import argparse
import csv
import os
import statistics
import subprocess
import sys

here = Path(__file__).resolve().parent
base = here.parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("dest", type=Path, help="new directory for measurements")
parser.add_argument("--build", type=Path, default=base/"build-refine")
parser.add_argument("--src", type=Path, default=base,
                    help="matching git tree for shaders, headers and runtime assets")
parser.add_argument("--assets",type=Path,help="assets staged beside the exact capture binary, if separate")
parser.add_argument("--districts",action="store_true",help="also inspect grove, pool and shore beyond Qu Yuan")
parser.add_argument("--captures", type=Path, help="optional exact GL station CSV, consulted before baseline")
parser.add_argument("--frames", default="K1A1558 K1A1566 K1A1575 O02 T02 quyuan quyuan-lotus")
parser.add_argument("--report", action="store_true", help="only tabulate existing measurements")
args = parser.parse_args()
out = args.dest.resolve()
src, binary = args.src.resolve(), args.build.resolve()
if not args.report:
    out.mkdir(parents=True, exist_ok=False)
    glm, = (binary / "vendor").glob("glm-*")
    subprocess.run([sys.executable, "final/tools/westlake/camera-audit/src/vertices.py", out],
                   cwd=src, check=True)
    cmd = [os.environ.get("CXX","c++"), "-std=c++17","-DNDEBUG","-O3","-Wall","-Wextra","-Wpedantic",
           "-Iinclude","-Ifinal/include","-Ifinal/westlake","-I",out,"-isystem",glm, here/"bank_probe.cpp",
           binary/"liborchard.a","-o",out/"bank_probe"]
    if sys.platform == "darwin":
        cmd += ["-framework","AudioToolbox"]
    subprocess.run(cmd,cwd=src,check=True)
    requested = set(args.frames.split())
    poses = []
    keys = "frame width height eye_x eye_y eye_z dir_x dir_y dir_z fov_y".split()
    for capture in [args.captures,here.parent / "survey/baseline.csv"]:
        if not capture:
            continue
        with capture.open(encoding="utf-8-sig") as stream:
            rows=list(csv.DictReader(stream))
        for r in rows:
            if r["frame"] not in requested:
                continue
            season = [float(r[k]) for k in "spring summer autumn winter".split()]
            if max(season) < .999:
                raise ValueError(f"{r['frame']} uses a seasonal blend")
            poses.append(" ".join([r[k] for k in keys] + [str(season.index(max(season))),r["weather"],
                                                         r["hour"],r["sim_s"]]))
            requested.remove(r["frame"])
    if requested:
        raise KeyError(requested)
    data = "\n".join(poses) + "\n"
    (out/"poses.txt").write_text(data,encoding="ascii")
    engine=[out/"bank_probe",args.assets.resolve() if args.assets else src/"final/assets",out]
    if args.districts:
        engine += ["--districts"]
    subprocess.run(engine, cwd=src, input=data,text=True,check=True)
print("frame, width, occupied columns, median top, median height, waterplant pixels, stem, spent, green")
for frame in sorted(out.glob("*-columns.csv")):
    with frame.open() as stream:
        rows = [list(map(int,row)) for row in list(csv.reader(stream))[1:]]
    visible = [row for row in rows if row[2] > 0]
    if visible:
        cols = list(zip(*visible))
        print(frame.stem[:-8],len(rows),len(visible),*(statistics.median(col) for col in cols[1:3]),
              *(sum(col) for col in cols[2:]), sep=", ")

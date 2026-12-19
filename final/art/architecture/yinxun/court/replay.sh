#!/bin/sh
# From the repository root. Use a new output directory for each replay.
set -eu
STEP=$(dirname "$0")
OUT=$1
B=${BLENDER:-blender}
P=${PYTHON:-python3}
A=final/art/architecture
G=$A/yinxun/court
T=final/tools/studio
FIRST=2ded3045a407dcd022896003b9f5ed727c3ce3d7
export PYTHONDONTWRITEBYTECODE=1
mkdir "$OUT"
mkdir "$OUT/original" "$OUT/base"
batch() {
  "$B" -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 "$@"
}
git show "$FIRST:$A/QuyuanPavilion.blend" >"$OUT/original/QuyuanPavilion.blend"
git show "$FIRST:$A/QuyuanTerrace.blend" >"$OUT/base/QuyuanTerrace.blend"
batch "$OUT/original/QuyuanPavilion.blend" -P "$A/yinxun/stamp.py" -- "$OUT/slots" --returns --south
batch "$OUT/original/QuyuanPavilion.blend" -P "$A/yinxun/sight.py" -- "$OUT/original/sight.json"
for group in original slots
do
    batch "$OUT/$group/QuyuanPavilion.blend" -P "$T/export.py" -- "$OUT/$group/wlx"
done
batch "$OUT/original/QuyuanPavilion.blend" -P "$A/yinxun/fit.py" -- "$OUT/steps" steps
batch "$OUT/steps/QuyuanPavilion.blend" -P "$A/yinxun/fit.py" -- "$OUT/base"
batch "$OUT/base/QuyuanPavilion.blend" -P "$G/fit.py" -- "$OUT/south"
batch "$OUT/south/QuyuanPavilion.blend" -P "$G/north.py" -- "$OUT/joined"
batch "$OUT/joined/QuyuanPavilion.blend" -P "$T/export.py" -- "$OUT/joined/wlx"
batch "$OUT/joined/QuyuanPavilion.blend" -P "$STEP/press.py" -- "$OUT/fitted"
batch "$OUT/south/QuyuanPavilion.blend" -P "$T/export.py" -- "$OUT/south/wlx"
batch "$OUT/base/QuyuanTerrace.blend" -P "$G/fit.py" -- "$OUT/partial"
batch "$OUT/partial/QuyuanTerrace.blend" -P "$G/extend.py" -- "$OUT/fitted"
batch "$OUT/partial/QuyuanTerrace.blend" -P "$T/export.py" -- "$OUT/partial/wlx"
for master in QuyuanPavilion QuyuanTerrace
do
    for group in base fitted
    do
        batch "$OUT/$group/$master.blend" -P "$T/export.py" -- "$OUT/$group/wlx"
    done
done
for group in base south partial joined fitted
do
    "$P" -B "$T/cook.py" "$OUT/$group/wlx" "$OUT/$group/studio" "$OUT/$group/audit"
done
batch -P "$A/check_quyuan.py" -- "$OUT/fitted" "$OUT/contacts.json"
batch "$OUT/fitted/QuyuanPavilion.blend" -P "$A/yinxun/sight.py" -- "$OUT/fitted/sight.json"
"$P" -B "$A/yinxun/verify.py" "$OUT/fitted/wlx" "$OUT/fitted/studio" --cuts \
    --base "$OUT/original/wlx" --slots "$OUT/slots/wlx" --output "$OUT/east.json"
"$P" -B "$G/verify_court.py" "$OUT/joined" "$OUT/fitted" --pavilion-base "$OUT/base" \
    --pavilion-south "$OUT/south" --terrace-base "$OUT/base" --terrace-partial "$OUT/partial" --output "$OUT/joined.json"
"$P" -B "$G/verify_court.py" "$OUT/fitted" --output "$OUT/verify.json"
"$P" -B "$STEP/verify_press.py" "$OUT/joined" "$OUT/fitted" --output "$OUT/press.json"

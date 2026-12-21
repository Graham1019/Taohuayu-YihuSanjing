#!/bin/sh
# From a completed tea-seat replay directory, produce a separate final pair.
set -eu
export PYTHONDONTWRITEBYTECODE=1
PARENT=${1:?tea-seat output directory}
OUT=${2:?new output directory}
HERE=$(dirname "$0")
B=${BLENDER:-blender}
P=${PYTHON:-python3}
A=final/art/architecture
CHECKS=${YINXUN_CHECKS:-$A/yinxun}
T=final/tools/studio
PRE="$PARENT/fitted"
AFTER="$OUT/fitted"
test -f "$PRE/tea-seat.json"
test -f "$PARENT/contacts.json"
mkdir "$OUT"
batch() {
    "$B" -b --factory-startup --disable-autoexec -t 2 --python-exit-code 1 "$@"
}
batch "$PRE/QuyuanTerrace.blend" -P "$HERE/recess.py" -- "$AFTER"
cp "$PRE/QuyuanPavilion.blend" "$AFTER/QuyuanPavilion.blend"
for master in QuyuanPavilion QuyuanTerrace
do
    batch "$AFTER/$master.blend" -P "$T/export.py" -- "$AFTER/wlx"
done
"$P" -B "$T/cook.py" "$AFTER/wlx" "$AFTER/studio" "$AFTER/audit"
for key in qy-s qy-m qy-d qy-f quay-m quay-d quay-f
do
    cmp "$PRE/studio/architecture/$key.wlm" "$AFTER/studio/architecture/$key.wlm"
done
batch -P "$A/check_quyuan.py" -- "$AFTER" "$OUT/contacts.json"
cmp "$PARENT/contacts.json" "$OUT/contacts.json"
"$P" -B "$HERE/verify_gable.py" "$PRE" "$AFTER"
"$P" -B "$CHECKS/verify.py" "$AFTER/wlx" "$AFTER/studio" --cuts --output "$OUT/east.json"
"$P" -B "$CHECKS/court/verify_court.py" "$AFTER" --output "$OUT/court.json"

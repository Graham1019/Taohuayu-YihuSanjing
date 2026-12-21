#!/bin/sh
# Keep the gable, the fitted roundels, and the supplementary return checks separate.
set -eu
export PYTHONDONTWRITEBYTECODE=1
PARENT=${1:?gable-edge output directory}
OUT=${2:?new output directory}
HERE=$(dirname "$0")
B=${BLENDER:-blender}
P=${PYTHON:-python3}
A=final/art/architecture
CHECKS=${YINXUN_CHECKS:-$A/yinxun}
T=final/tools/studio
test -f "$PARENT/fitted/gable-edge.json"
test -f "$PARENT/contacts.json"
mkdir "$OUT"
mkdir "$OUT/roundels"
batch() {
    "$B" -b --factory-startup --disable-autoexec -t 2 --python-exit-code 1 "$@"
}
stage() {
    PRE="$1/fitted"
    RESULT="$2"
    AFTER="$RESULT/fitted"
    batch "$PRE/QuyuanTerrace.blend" -P "$HERE/$3.py" -- "$AFTER"
    cp "$PRE/QuyuanPavilion.blend" "$AFTER/QuyuanPavilion.blend"
    for master in QuyuanPavilion QuyuanTerrace
    do
        batch "$AFTER/$master.blend" -P "$T/export.py" -- "$AFTER/wlx"
    done
    "$P" -B "$T/cook.py" "$AFTER/wlx" "$AFTER/studio" "$AFTER/audit"
    VERIFY="$4"
    shift 4
    for key in qy-s qy-m qy-d qy-f "$@"
    do
        cmp "$PRE/studio/architecture/$key.wlm" "$AFTER/studio/architecture/$key.wlm"
    done
    batch -P "$A/check_quyuan.py" -- "$AFTER" "$RESULT/contacts.json"
    "$P" -B "$HERE/$VERIFY.py" "$PRE" "$AFTER"
    "$P" -B "$CHECKS/verify.py" "$AFTER/wlx" "$AFTER/studio" --cuts --output "$RESULT/east.json"
    "$P" -B "${COURT_VERIFY:-$CHECKS/court/verify_court.py}" "$AFTER" --output "$RESULT/court.json"
}
stage "$PARENT" "$OUT/roundels" fit_caps verify_caps quay-f
stage "$OUT/roundels" "$OUT" turn_courses verify_courses quay-s quay-m

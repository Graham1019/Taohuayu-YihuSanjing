#!/bin/sh
# Run from the repository root. Supply a new output directory.
set -eu
export PYTHONDONTWRITEBYTECODE=1
HERE=$(dirname "$0")
OUT=${1:?new output directory}
MODE=${2:-direct}
B=${BLENDER:-blender}
P=${PYTHON:-python3}
A=final/art/architecture
Y=$A/yinxun
CHECKS=${YINXUN_CHECKS:-$Y}
T=final/tools/studio
REV=d79d72e80f5701a2b821ce14d7ce708f59ffcc0e
mkdir "$OUT"
batch() {
  "$B" -b --factory-startup --disable-autoexec -t 2 --python-exit-code 1 "$@"
}
cook_pair() {
  for master in QuyuanPavilion QuyuanTerrace
  do
    batch "$1/$master.blend" -P "$T/export.py" -- "$1/wlx"
  done
  "$P" -B "$T/cook.py" "$1/wlx" "$1/studio" "$1/audit"
}
case "$MODE" in
  direct)
    PRE="$OUT/before"
    mkdir "$PRE"
    for master in QuyuanPavilion QuyuanTerrace
    do
      git show "$REV:$A/$master.blend" > "$PRE/$master.blend"
    done
    cook_pair "$PRE"
    "$P" -B "$Y/verify.py" "$PRE/wlx" "$PRE/studio" --cuts --output "$PRE/east.json"
    "$P" -B "$Y/court/verify_court.py" "$PRE" --output "$PRE/court.json"
    batch "$PRE/QuyuanPavilion.blend" -P "$Y/sight.py" -- "$PRE/sight.json"
    ;;
  --from-b6)
    BLENDER="$B" PYTHON="$P" sh "$Y/court/replay.sh" "$OUT/history"
    PRE="$OUT/history/fitted"
    ;;
  *)
    echo "Expected direct or --from-b6" >&2
    exit 2
    ;;
esac
AFTER="$OUT/fitted"
batch "$PRE/QuyuanPavilion.blend" -P "$HERE/return_tiles.py" -- "$AFTER"
cp "$PRE/QuyuanTerrace.blend" "$AFTER/QuyuanTerrace.blend"
cook_pair "$AFTER"
for k in qy-s quay-s quay-m quay-d quay-f
do
    cmp "$PRE/studio/architecture/$k.wlm" "$AFTER/studio/architecture/$k.wlm"
done
for d in "$PRE" "$AFTER"
do
    batch "$d/QuyuanPavilion.blend" -P "$HERE/readback.py" -- "$d/readback.json"
done
batch -P "$A/check_quyuan.py" -- "$AFTER" "$OUT/contacts.json"
batch "$AFTER/QuyuanPavilion.blend" -P "$Y/sight.py" -- "$AFTER/sight.json"
cmp "$PRE/sight.json" "$AFTER/sight.json"
"$P" -B "$HERE/verify_return.py" "$PRE" "$AFTER"
"$P" -B "$HERE/views.py" > "$OUT/return.txt"
"$P" -B "$CHECKS/verify.py" "$AFTER/wlx" "$AFTER/studio" --cuts --output "$OUT/east.json"
"$P" -B "$CHECKS/court/verify_court.py" "$AFTER" --output "$OUT/court.json"

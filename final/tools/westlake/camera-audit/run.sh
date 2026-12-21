#!/bin/sh
# CPU only. Supply a checkout with a matching native orchard static library.
set -eu
root=${1:-.}
here=$(CDPATH= cd "$(dirname "$0")" && pwd)
cd "$root"
build=${2:-build-release}
out=${3:-"$here/replay"}
src="$here/src"
test -s "$build/liborchard.a" && test -f final/assets/shaders/plantVertex.glsl || {
    echo "Supply a project path and its built native orchard library." >&2
    exit 2
}
mkdir -p "$out"
shasum -a 256 "$build/liborchard.a" final/westlake/CameraRails.inl final/westlake/FramePlates.hpp \
  final/assets/shaders/westWave.glsl final/assets/shaders/waterline.glsl final/westlake/Studio.cpp \
  final/assets/shaders/plantVertex.glsl final/assets/shaders/westShape.glsl final/westlake/Model.hpp \
  final/assets/WestLake.bin final/westlake/West.hpp final/westlake/West.cpp final/westlake/architecture/*.cpp final/westlake/architecture/*.inl \
  final/westlake/flora/*.cpp final/westlake/flora/*.inl final/westlake/Overlooks.inl \
  final/assets/studio/*/*.wlm final/assets/studio/daylight.bin "$src"/*.hpp "$src"/*.cpp "$src"/*.py \
  "$here/run.sh" >"$out/input.sha256"
python3 "$src/vertices.py" "$out"
build_probe(){
    "${CXX:-clang++}" -std=c++17 -O3 -DNDEBUG -Wall -Wextra -Wpedantic \
      -Ifinal/include -Iinclude -Ifinal/westlake -I"$out" \
      -isystem "$build/vendor/glm-1.0.3" "$1" "$build/liborchard.a" \
      -framework AudioToolbox -o "$out/$2"
}
build_probe "$src/audit.cpp" audit
build_probe "$src/geometry.cpp" geometry
build_probe final/westlake/architecture/WestWalkCheck.cpp walk
status=0
"$out/geometry" "$out/model" >"$out/geometry.log" 2>&1 || status=1
cat "$out/geometry.log"
for mode in walk garden lotus approaches
do
    flag="--$mode"
    if [ "$mode" = walk ]; then flag=; fi
    "$out/walk" final/assets $flag >"$out/$mode.log" 2>&1 || status=1
    grep -E 'samples|approaches|Cannot stand|Stop on|Blocked endpoint' "$out/$mode.log" || status=1
done
for item in regular:1.777777777777778 wide:3.555555555555555 native:native
do
    name=${item%:*}
    "$out/audit" "${item#*:}" "$out/$name" >"$out/$name.log" 2>&1 || status=1
    tail -1 "$out/$name.log"
    test "$(wc -l <"$out/${name}_events.csv")" -eq 1 || status=1
done
python3 -B "$src/lotus.py" "$out" --views "$out/native_views.csv" >"$out/lotus_fit.log" 2>&1 || status=1
python3 -B "$src/ridgeline.py" final/assets/WestLake.bin "$out" >"$out/ridges.log" 2>&1 || status=1
cat "$out/lotus_fit.log" "$out/ridges.log"
shasum -a 256 -c "$out/input.sha256" >"$out/verify.log" || status=1
exit "$status"

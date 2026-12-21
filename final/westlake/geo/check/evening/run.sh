#!/bin/sh
# macOS CPU-only reference pass. Writes exclusively to a scratch directory.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root="${WL_ROOT:-$here}"
while [ ! -f "$root/final/westlake/geo/Geo.hpp" ]; do
    parent=$(dirname "$root")
    if [ "$root" = "$parent" ]; then echo "Set WL_ROOT to the source tree" >&2; exit 1; fi
    root=$parent
done
root=$(cd "$root" && pwd)
build="${WL_BUILD:-$root/build-release}"
F="$root/final/westlake"
out=$(mktemp -d "${WL_SCRATCH:-${TMPDIR:-/tmp}}/shore-audit.XXXXXXXX")
echo "CPU data and candidate table in $out"
compiler="${CXX:-c++}"
python_path="${PYTHON:-$root/build-geo/env/bin/python}"
if [ ! -x "$python_path" ]; then python_path=python3; fi
export WL_ROOT="$root" PYTHONDONTWRITEBYTECODE=1
"$compiler" -std=c++17 -O3 -Wall -Wextra -Wl,-dead_strip -I "$root/final/include" -I "$F" -I "$root/include" -I "$build/vendor/glm-1.0.3" \
    "$F"/geo/Geo.cpp "$F"/architecture/Architecture.cpp "$F"/flora/Flora.cpp \
    "$F"/West.cpp "$F"/Life.cpp "$F"/Light.cpp "$F"/Drift.cpp \
    "$here"/Survey.cpp "$build/liborchard.a" -framework AudioToolbox -o "$out/survey_probe"
"$compiler" -std=c++17 -O3 -Wall -Wextra -Wl,-dead_strip -I "$root/final/include" -I "$F" -I "$root/include" -I "$build/vendor/glm-1.0.3" \
    "$here"/Installed.cpp "$build/liborchard.a" -framework AudioToolbox -o "$out/installed"
"$python_path" "$here"/choose.py --exe "$out/survey_probe" --installed "$out/installed" --output "$out" "$@"

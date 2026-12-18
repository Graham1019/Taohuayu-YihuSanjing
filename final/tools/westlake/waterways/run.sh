#!/bin/sh
# Usage from the source root after a Release build of orchard.
set -eu
kit=$(cd "$(dirname "$0")" && pwd)
export SOURCE_TREE=$(cd "$kit/../../../.." && pwd)
export APP_BUILD=$(cd "${1:-build-lumina}" && pwd)
python_path="${PYTHON:-python3}"
export PYTHONDONTWRITEBYTECODE=1
cmp "$kit/orbits-visible.json" "$kit/orbits.json"
work="$APP_BUILD/waterways"
mkdir -p "$work"
cp "$kit"/*.sh "$kit"/*.py "$kit"/sight.cpp "$kit"/README.md "$kit"/*.json "$work"
cd "$work"
sh compile.sh
"$python_path" validate.py
"$python_path" composition.py
"$python_path" diagram.py
shasum -a 256 -c SHA256.txt
shasum -a 256 compile.sh run.sh diagram.py composition.py README.md *.csv TrafficPlan.png >Evidence.sha256
shasum -a 256 -c Evidence.sha256

#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Mac host. Only link dependencies from the previously compiled orchard.
F="$SOURCE_TREE/final/westlake"
c++ -std=c++17 -O3 -Wall -Wextra -Wl,-dead_strip -I "$SOURCE_TREE/final/include" -I "$F" -I "$SOURCE_TREE/include" -I "$APP_BUILD/vendor/glm-1.0.3" \
    "$F"/geo/Geo.cpp "$F"/architecture/Architecture.cpp "$F"/flora/Flora.cpp \
    "$F"/West.cpp "$F"/Life.cpp "$F"/Light.cpp "$F"/Drift.cpp \
    sight.cpp "$APP_BUILD/liborchard.a" -framework AudioToolbox -o sight

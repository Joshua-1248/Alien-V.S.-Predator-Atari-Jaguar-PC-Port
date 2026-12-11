#!/bin/sh
# Run the actual shared HUD capture, without a ROM or a graphics driver.
# Usage: sh new/jaguar/avp_gpu/tests/run_popup_direct_capture_r864.sh [project-root] [cmake-build-root]
set -eu
src=${1:-.}
bld=${2:-build}
src=$(cd "$src" && pwd)
bld=$(cd "$bld" && pwd)
inc="$bld/avp_port_source/include"
if [ ! -f "$inc/hud_message.h" ]; then
    echo "Missing projected original headers: configure the project with CMake first ($inc)" >&2
    exit 2
fi
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for cc in gcc clang; do
    "$cc" -O1 -ffunction-sections -fdata-sections \
      -I"$src/new" -I"$inc" \
      -I"$bld/avp_port_source/new/multiplayer" \
      -I"$bld/avp_port_source/third_party/musashi" \
      -I"$src/new/pc_host/include" \
      "$src/new/jaguar/avp_gpu/tests/test_popup_direct_capture_r864.c" \
      "$src/new/jaguar/avp_gpu/texture_filter.c" \
      "$src/new/jaguar/avp_gpu/thermal_vision.c" \
      "$src/new/jaguar/hw/cry.c" \
      -Wl,--gc-sections -lm -lz -pthread -o "$out/test"
    echo "[$cc]"
    "$out/test"
done

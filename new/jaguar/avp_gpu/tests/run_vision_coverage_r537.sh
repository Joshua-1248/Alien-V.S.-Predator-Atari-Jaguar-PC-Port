#!/bin/sh
set -eu
rom=$1
build=$2
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
python3 new/game_micro_optimization/tests/extract_fp_retail_r529.py "$rom" "$out/retail"
for cc in gcc clang; do
 "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$build/avp_port_source/include" -I"$build/avp_port_source/new" -I"$build/avp_port_source/new/pc_host/include" new/jaguar/avp_gpu/tests/test_vision_coverage_r537.c new/jaguar/avp_gpu/fp_overlay.c new/jaguar/avp_gpu/presentation_interp.c new/jaguar/avp_gpu/texture_filter.c new/jaguar/avp_gpu/thermal_vision.c new/jaguar/avp_gpu/maze2_occlusion.c new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/test"
 "$out/test" "$out/retail"
done

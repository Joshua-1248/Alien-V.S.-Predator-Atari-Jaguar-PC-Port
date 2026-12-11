#!/bin/sh
set -eu
rom=$1
build=$2
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
python3 new/game_micro_optimization/tests/extract_fp_retail_r529.py "$rom" "$out/retail"
t=new/jaguar/avp_gpu
for cc in gcc clang; do
 "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$build/avp_port_source/include" -I"$build/avp_port_source/new" -I"$build/avp_port_source/new/pc_host/include" "$t/tests/test_native_live_r558.c" "$t/fp_overlay.c" "$t/presentation_interp.c" "$t/texture_filter.c" "$t/thermal_vision.c" "$t/maze2_occlusion.c" new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/test"
 echo "$cc"; "$out/test" "$out/retail"
done
clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Inew -I"$build/avp_port_source/include" -I"$build/avp_port_source/new" -I"$build/avp_port_source/new/pc_host/include" "$t/tests/test_native_live_r558.c" "$t/fp_overlay.c" "$t/presentation_interp.c" "$t/texture_filter.c" "$t/thermal_vision.c" "$t/maze2_occlusion.c" new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/test-san"
echo ASan/UBSan; "$out/test-san" "$out/retail"

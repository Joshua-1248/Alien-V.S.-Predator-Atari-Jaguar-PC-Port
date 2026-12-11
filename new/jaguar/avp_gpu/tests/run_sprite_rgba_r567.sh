#!/bin/sh
# Run from SOURCE; argument is configured avp_port_source directory.
set -eu
p=$1
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu
for cc in gcc clang; do
 "$cc" -O3 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_sprite_rgba_r567.c" "$t/texture_filter.c" -Wl,--gc-sections -lm -pthread -o "$out/sampler"
 echo "$cc isolated"; "$out/sampler"
 "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_sprite_dispatch_r567.c" "$t/texture_filter.c" "$t/thermal_vision.c" "$t/maze2_occlusion.c" new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/dispatch"
 echo "$cc production"; "$out/dispatch"
done
clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_sprite_dispatch_r567.c" "$t/texture_filter.c" "$t/thermal_vision.c" "$t/maze2_occlusion.c" new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/dispatch-san"
NO_BENCH=1 "$out/dispatch-san"

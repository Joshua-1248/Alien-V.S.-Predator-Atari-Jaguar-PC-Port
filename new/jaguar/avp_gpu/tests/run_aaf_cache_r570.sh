#!/bin/sh
# From SOURCE: run_aaf_cache_r570.sh ROM /path/to/configured/avp_port_source
set -eu
rom=$1
p=$2
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu
for cc in gcc clang; do
 "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_aaf_cache_r570.c" "$t/texture_filter.c" "$t/thermal_vision.c" "$t/maze2_occlusion.c" new/jaguar/hw/cry.c new/jaguar/avp_resources/retail_resources.c -Wl,--gc-sections -lm -pthread -lz -o "$out/test-$cc"
 "$out/test-$cc" "$rom"
done
clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_aaf_cache_r570.c" "$t/texture_filter.c" "$t/thermal_vision.c" "$t/maze2_occlusion.c" new/jaguar/hw/cry.c new/jaguar/avp_resources/retail_resources.c -Wl,--gc-sections -lm -pthread -lz -o "$out/test-san"
NO_BENCH=1 "$out/test-san" "$rom"

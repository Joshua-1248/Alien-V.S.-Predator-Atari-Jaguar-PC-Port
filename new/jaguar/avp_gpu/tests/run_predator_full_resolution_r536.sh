#!/bin/sh
set -eu
build=$1
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for cc in gcc clang; do
    "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$build/avp_port_source/include" -I"$build/avp_port_source/new" -I"$build/avp_port_source/new/pc_host/include" new/jaguar/avp_gpu/tests/test_predator_full_resolution_r536.c new/jaguar/avp_gpu/thermal_vision.c new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/test"
    "$out/test"
    if [ "$#" -ge 2 ]; then "$out/test" "$2"; fi
done

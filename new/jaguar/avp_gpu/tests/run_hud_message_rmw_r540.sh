#!/bin/sh
set -eu
rom=$1
project=$2
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
for cc in gcc clang; do
    echo "$cc"
    "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$project/include" -I"$project/new" -I"$project/new/pc_host/include" new/jaguar/avp_gpu/tests/test_hud_message_rmw_r540.c new/jaguar/avp_gpu/texture_filter.c new/jaguar/avp_gpu/thermal_vision.c new/jaguar/hw/cry.c -Wl,--gc-sections -lm -lz -pthread -o "$out/test"
    "$out/test" "$rom"
done

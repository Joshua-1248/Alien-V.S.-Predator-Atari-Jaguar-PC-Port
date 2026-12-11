#!/bin/sh
# From SOURCE: run_hud_layers_r534.sh /path/to/AVP.jag /path/to/configured/build
set -eu
rom=$1
build=$2
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
for cc in gcc clang; do
    "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$build/avp_port_source/include" -I"$build/avp_port_source/new" -I"$build/avp_port_source/new/pc_host/include" new/jaguar/avp_gpu/tests/test_hud_layers_r534.c new/jaguar/avp_gpu/texture_filter.c new/jaguar/avp_gpu/thermal_vision.c new/jaguar/hw/cry.c -Wl,--gc-sections -lm -pthread -o "$out/test"
    "$out/test" "$rom"
done

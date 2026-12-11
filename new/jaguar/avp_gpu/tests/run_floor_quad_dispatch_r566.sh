#!/bin/sh
# Run from SOURCE. Argument: configured CMake projected source tree.
set -eu
p=$1
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu
for cc in gcc clang; do
  if [ "$cc" = gcc ]; then cxx=g++; else cxx=clang++; fi
  "$cxx" -O2 -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" -c "$t/visual_bridge.cpp" -o "$out/bridge.o"
  "$cxx" -O2 -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" -c "$t/projection.cpp" -o "$out/projection.o"
  "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_floor_quad_dispatch_r566.c" new/jaguar/hw/cry.c "$t/texture_filter.c" "$t/maze2_column.c" "$out/bridge.o" "$out/projection.o" -Wl,--gc-sections,--wrap=avp_filter_floor_quad_r566 -lstdc++ -lm -pthread -o "$out/test"
  echo "$cc"; "$out/test"
done
clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Inew -I"$p/include" -I"$p/new" -I"$p/new/pc_host/include" "$t/tests/test_floor_quad_dispatch_r566.c" new/jaguar/hw/cry.c "$t/texture_filter.c" "$t/maze2_column.c" "$out/bridge.o" "$out/projection.o" -Wl,--gc-sections,--wrap=avp_filter_floor_quad_r566 -lstdc++ -lm -pthread -o "$out/test-san"
echo ASan/UBSan; "$out/test-san"

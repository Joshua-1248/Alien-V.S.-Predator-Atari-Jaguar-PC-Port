#!/bin/sh
# Run from SOURCE with configured projected source tree and original trace.
set -eu
project=$1
trace=$2
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for cc in gcc clang; do
  echo "$cc"
  "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$project/include" -I"$project/new" -I"$project/new/pc_host/include" new/jaguar/avp_gpu/tests/test_tracker_compass_r542.c "$project/src/game/maze.c" -Wl,--gc-sections -lm -o "$out/test"
  "$out/test" "$trace"
done

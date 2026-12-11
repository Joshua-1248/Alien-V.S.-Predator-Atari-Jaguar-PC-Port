#!/bin/sh
# Run from SOURCE, with CMake's projected source path as the first argument.
set -eu
p=$1; t=new/jaguar/avp_gpu; out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
for cc in gcc clang; do
 "$cc" -O2 -Wall -Wextra -Werror -Inew -I"$p/include" -I"$p/new" -ffunction-sections -fdata-sections "$t/tests/test_fp_replacement_cache_r564.c" "$t/texture_filter.c" -Wl,--gc-sections -lm -o "$out/test"
 echo "$cc"; "$out/test"
done
clang -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Inew -I"$p/include" -I"$p/new" -ffunction-sections -fdata-sections "$t/tests/test_fp_replacement_cache_r564.c" "$t/texture_filter.c" -Wl,--gc-sections -lm -o "$out/san"
echo ASan/UBSan; "$out/san"

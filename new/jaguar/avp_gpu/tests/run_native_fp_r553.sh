#!/bin/sh
# Run from SOURCE/ with the user's own exact retail ROM.
set -eu
rom=$1
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
for cc in gcc clang; do
    "$cc" -std=c11 -O2 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Inew -Inew/jaguar -Iinclude new/jaguar/avp_gpu/tests/test_native_fp_r553.c new/jaguar/avp_gpu/fp_overlay.c new/jaguar/hw/cry.c new/jaguar/avp_resources/retail_resources.c -Wl,--gc-sections -lm -lz -o "$out/test-$cc"
    "$out/test-$cc" "$rom" > "$out/$cc.log"; cat "$out/$cc.log"
done
diff -u "$out/gcc.log" "$out/clang.log"
clang -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -ffunction-sections -fdata-sections -Inew -Inew/jaguar -Iinclude new/jaguar/avp_gpu/tests/test_native_fp_r553.c new/jaguar/avp_gpu/fp_overlay.c new/jaguar/hw/cry.c new/jaguar/avp_resources/retail_resources.c -Wl,--gc-sections -lm -lz -o "$out/test-san"
"$out/test-san" "$rom"

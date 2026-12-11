#!/bin/sh
# Run from SOURCE with your own canonical retail ROM.
set -eu
rom=$1
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu/tests
for cc in gcc clang; do
    "$cc" -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_vmode_r556.c" new/jaguar/hw/cry.c -lz -o "$out/test-$cc"
    "$out/test-$cc" "$rom" > "$out/$cc.log"; cat "$out/$cc.log"
done
diff -u "$out/gcc.log" "$out/clang.log"
clang -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Inew -Iinclude "$t/test_native_vmode_r556.c" new/jaguar/hw/cry.c -lz -o "$out/test-san"
"$out/test-san" "$rom"

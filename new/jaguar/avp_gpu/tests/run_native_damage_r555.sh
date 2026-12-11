#!/bin/sh
# From SOURCE, with a user-owned retail ROM. Optional second argument is a
# previously built Jaguar reference directory for the diagnostic OP trace.
set -eu
rom=$1
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu/tests
for cc in gcc clang; do
    "$cc" -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_damage_r555.c" new/jaguar/hw/cry.c -lz -o "$out/test-$cc"
    "$out/test-$cc" "$rom" > "$out/$cc.log"; cat "$out/$cc.log"
done
diff -u "$out/gcc.log" "$out/clang.log"
clang -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Inew -Iinclude "$t/test_native_damage_r555.c" new/jaguar/hw/cry.c -lz -o "$out/test-san"
"$out/test-san" "$rom"
if [ "$#" -gt 1 ]; then
    build=$2
    patch -o "$out/ref_trace.c" new/jaguar/refmachine/jag_machine.c "$t/ref_damage_r555.patch"
    gcc -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude -Ithird_party/musashi "$t/trace_damage_r555.c" "$out/ref_trace.c" "$build/libavp_jag_refmachine.a" "$build/libavp_jaguar_trm.a" "$build/libavp_musashi.a" new/jaguar/hw/cry.c -lm -lz -o "$out/trace"
    "$out/trace" "$rom" 2600 30 '1250:4:4,2300:6:20000'
fi

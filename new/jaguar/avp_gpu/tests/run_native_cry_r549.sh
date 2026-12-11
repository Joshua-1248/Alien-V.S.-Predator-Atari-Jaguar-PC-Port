#!/bin/sh
# Copy the R549 new/ additions into R544 SOURCE. Run from SOURCE.
# Optional second argument: existing configured and built reference directory.
set -eu
rom=$1; build=${2:-}
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
t=new/jaguar/avp_gpu/tests
for cc in gcc clang; do
  "$cc" -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_cry_r549.c" new/jaguar/hw/cry.c -lz -o "$out/test"
  "$out/test" "$rom" > "$out/$cc.log"
done
cat "$out/gcc.log"; diff -u "$out/gcc.log" "$out/clang.log"
clang -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_cry_r549.c" new/jaguar/hw/cry.c -lz -o "$out/sanitized"
"$out/sanitized" "$rom"
if [ -n "$build" ]; then
  patch -o "$out/ref_trace.c" new/jaguar/refmachine/jag_machine.c "$t/ref_cry_r549.patch"
  gcc -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude -Ithird_party/musashi "$t/trace_cry_r549.c" "$out/ref_trace.c" "$build/libavp_jag_refmachine.a" "$build/libavp_jaguar_trm.a" "$build/libavp_musashi.a" new/jaguar/hw/cry.c -lm -lz -o "$out/trace"
  "$out/trace" "$rom" 2600 60 '1250:4:4,2300:6:20000'
fi

#!/bin/sh
# Merge the package's new/ into R544 SOURCE (or use an isolated copy).
# Run from SOURCE. Optional second argument: configured, built R544 reference
# build directory containing the five static archives. No game ROM is shipped.
set -eu
rom=$1; build=${2:-}
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu/tests
for cc in gcc clang; do
    "$cc" -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_flat_r550.c" new/jaguar/hw/cry.c -lm -o "$out/test"
    "$out/test" > "$out/$cc.log"; cat "$out/$cc.log"
    if [ -n "$build" ]; then
        if [ "$cc" = gcc ]; then cxx=g++; else cxx=clang++; fi
        "$cc" -O2 -std=c11 -Wall -Wextra -Werror -Inew -Iinclude -Ithird_party/musashi -c "$t/trace_flat_r550.c" -o "$out/trace.o"
        "$cxx" -O2 -std=c++17 -Wall -Wextra -Werror -Inew -Iinclude -c "$t/compare_flat_r550.cpp" -o "$out/compare.o"
        "$cxx" -O2 -std=c++17 -Inew -Iinclude -c new/jaguar/avp_gpu/jagpeg.cpp -o "$out/jagpeg.o"
        "$cxx" "$out/trace.o" "$out/compare.o" "$out/jagpeg.o" -Wl,--start-group \
            "$build/libavp_gpu_original_native.a" "$build/libavp_jag_refmachine.a" "$build/libavp_jaguar_trm.a" \
            "$build/libavp_musashi.a" "$build/libavp_jaguar_compat.a" -Wl,--end-group -lm -lz -o "$out/trace"
        "$out/trace" "$rom" > "$out/retail-$cc.log"
        cat "$out/retail-$cc.log"
    fi
done
diff -u "$out/gcc.log" "$out/clang.log"
if [ -n "$build" ]; then diff -u "$out/retail-gcc.log" "$out/retail-clang.log"; fi
clang -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_flat_r550.c" new/jaguar/hw/cry.c -lm -o "$out/sanitized"
"$out/sanitized"

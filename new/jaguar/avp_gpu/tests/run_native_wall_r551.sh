#!/bin/sh
# Run from R544 SOURCE after merging this package's new/ directory.
# Arguments: retail ROM and R544 reference build directory containing the
# five static libraries. All probes operate on a private ROM; none is shipped.
set -eu
rom=$1; build=$2
printf '%s  %s\n' b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b "$rom" | sha256sum -c -
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
t=new/jaguar/avp_gpu/tests
for cc in gcc clang; do
    if [ "$cc" = gcc ]; then cxx=g++; else cxx=clang++; fi
    "$cc" -std=c11 -O2 -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_wall_r551.c" new/jaguar/hw/cry.c -lm -o "$out/test"
    "$out/test" > "$out/test-$cc.log"; cat "$out/test-$cc.log"
    "$cc" -O2 -std=c11 -Wall -Wextra -Werror -Inew -Iinclude -Ithird_party/musashi -c "$t/trace_wall_r551.c" -o "$out/trace.o"
    "$cxx" -O2 -std=c++17 -Wall -Wextra -Werror -Inew -Iinclude -c "$t/compare_wall_r551.cpp" -o "$out/compare.o"
    "$cc" -O2 -std=c11 -Wall -Wextra -Werror -Inew -Iinclude -c new/jaguar/avp_gpu/notice_composite.c -o "$out/notice.o"
    "$cxx" -O2 -std=c++17 -Inew -Iinclude -c new/jaguar/avp_gpu/jagpeg.cpp -o "$out/jagpeg.o"
    "$cxx" "$out/trace.o" "$out/compare.o" "$out/notice.o" "$out/jagpeg.o" -Wl,--start-group \
        "$build/libavp_gpu_original_native.a" "$build/libavp_jag_refmachine.a" "$build/libavp_jaguar_trm.a" \
        "$build/libavp_musashi.a" "$build/libavp_jaguar_compat.a" -Wl,--end-group -lm -lz -o "$out/trace"
    "$out/trace" "$rom" > "$out/retail-$cc.log"; cat "$out/retail-$cc.log"
done
diff -u "$out/test-gcc.log" "$out/test-clang.log"
diff -u "$out/retail-gcc.log" "$out/retail-clang.log"
clang -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Inew -Iinclude "$t/test_native_wall_r551.c" new/jaguar/hw/cry.c -lm -o "$out/sanitized"
"$out/sanitized"

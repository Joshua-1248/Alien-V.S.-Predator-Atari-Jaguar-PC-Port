#!/usr/bin/env bash
# Build the ROM-gated hardware Blitter diagnostic against a configured
# main build with AVP_BUILD_JAG_REFERENCE=ON. No ROM or SDK bundled.
set -euo pipefail
root="$(cd "$(dirname "$0")/../../.." && pwd)"
build="${1:?main build directory (AVP_BUILD_JAG_REFERENCE=ON)}"
out="${2:-$build/avp_gl_jag_blitter_retail_r801}"
"${CC:-cc}" -std=gnu11 -O2 -I"$root/include" -ffunction-sections -fdata-sections -Wl,--gc-sections \
  "$root/new/pc_host/tests/test_pc_gl_jag_blitter_retail_r801.c" "$root/tools/jagref/view3d_snapshot.c" \
  "$build/libavp_gpu_original_native.a" "$build/libavp_jag_refmachine.a" "$build/libavp_jaguar_trm.a" \
  "$build/libavp_jaguar_compat.a" "$build/libavp_musashi.a" -lm -lX11 -ldl -o "$out"

#!/bin/bash
# Linux/X11 diagnostic. Requires Xvfb, C compiler, Python 3, user's verified ROM.
set -eu
if [ "$#" -ne 2 ]; then echo "Usage: $0 /path/to/avp_pc /path/to/AVP.jag" >&2; exit 2; fi
exe=$(realpath "$1"); rom=$(realpath "$2"); here=$(cd "$(dirname "$0")"; pwd)
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
cc -O2 -fPIC -shared "$here/void_frame_probe_r599.c" -ldl -o "$D/probe.so"
cp "$exe" "$D/avp_pc"
cd "$D"
python3 - <<'PY'
import struct,zlib,pathlib
maze=bytearray(64*64*8)
maze[(32*64+63)*8+5]=1
hdr=struct.pack('>HHHH',64,64,2,0)
pathlib.Path('void.avpm').write_bytes(b'AVPMAP01'+struct.pack('>HHHHI',6,64,64,0,zlib.crc32(hdr)^zlib.crc32(maze))+hdr+maze)
PY
cat > settings.cfg <<CFG
local_multiplayer.enabled=false
video.renderer=software
video.aspect=1
video.window_mode=${AVP_VOID_WINDOW_MODE:-0}
video.window_width=2560
video.window_height=1440
video.presentation_hz=1000
video.vsync=false
video.show_fps=${AVP_VOID_SHOW_FPS:-false}
video.texture_filter=${AVP_VOID_FILTER:-0}
video.filter.hud=${AVP_VOID_HUD_FILTER:-true}
video.anisotropic_filter=0
enhancement.game_micro_optimization=true
enhancement.high_resolution_world=true
enhancement.smooth_presentation=${AVP_VOID_SMOOTH:-false}
enhancement.hi_res_textures=false
enhancement.prototype_texture_restoration=false
developer.full_cpu_systems=true
debug_mode_immediate_in_game=0
CFG
rate=${AVP_VOID_RATE:-1000}
case "$rate" in 240|1000) ;; *) echo "AVP_VOID_RATE must be 240 or 1000" >&2; exit 2;; esac
sed -i "s/^video.presentation_hz=1000$/video.presentation_hz=$rate/" settings.cfg
timeout_s=38
if [ "${AVP_VOID_MISSING_PRESENT:-0}" = 1 ]; then
    cc -O2 -Wall -Wextra -Werror -shared -fPIC "$here/../../pc_host/tests/xpresent_missing_idle_r597.c" -o "$D/libXpresent.so.1"
    sed -i 's/^video.vsync=false$/video.vsync=true/' settings.cfg
    export LD_LIBRARY_PATH="$D${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    timeout_s=${AVP_VOID_FAULT_TIMEOUT:-22}
fi
timeout -k 2s "$timeout_s" xvfb-run -a -s '-screen 0 2560x1440x24' bash -c 'export AVP_VOID_XSERVER_PID=$(pgrep -P "$PPID" -x Xvfb | head -n 1); exec env LD_PRELOAD="$1" AVP_SOFTWARE_TIMINGS=1 AVP_VOID_TRACE=1 "${@:2}"' _ "$D/probe.so" ./avp_pc --rom "$rom" --map-test "$D/void.avpm" --map-test-level 6 --map-test-no-enemies --map-test-x 63.5 --map-test-y 32.5 --map-test-heading 0

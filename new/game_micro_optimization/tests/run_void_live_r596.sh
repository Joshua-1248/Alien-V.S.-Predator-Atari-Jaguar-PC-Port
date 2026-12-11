#!/bin/bash
# Linux/X11 diagnostic. Requires Xvfb, C compiler, Python 3, user's verified ROM.
set -eu
if [ "$#" -ne 2 ]; then echo "Usage: $0 /path/to/avp_pc /path/to/AVP.jag" >&2; exit 2; fi
exe=$(realpath "$1"); rom=$(realpath "$2"); here=$(cd "$(dirname "$0")"; pwd)
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
cc -O2 -fPIC -shared "$here/void_frame_probe_r596.c" -ldl -o "$D/probe.so"
cp "$exe" "$D/avp_pc"
cd "$D"
python3 - <<'PY'
import struct,zlib,pathlib
maze=bytearray(64*64*8)
maze[(32*64+32)*8+5]=1
hdr=struct.pack('>HHHH',64,64,2,0)
pathlib.Path('void.avpm').write_bytes(b'AVPMAP01'+struct.pack('>HHHHI',6,64,64,0,zlib.crc32(hdr)^zlib.crc32(maze))+hdr+maze)
PY
cat > settings.cfg <<'CFG'
local_multiplayer.enabled=false
video.renderer=software
video.aspect=1
video.window_mode=0
video.window_width=2560
video.window_height=1440
video.presentation_hz=1000
video.vsync=false
video.show_fps=false
video.texture_filter=0
video.anisotropic_filter=0
enhancement.game_micro_optimization=true
enhancement.high_resolution_world=true
enhancement.smooth_presentation=false
enhancement.hi_res_textures=false
enhancement.prototype_texture_restoration=false
developer.full_cpu_systems=true
debug_mode_immediate_in_game=1
CFG
timeout -k 2s 22s xvfb-run -a -s '-screen 0 2560x1440x24' env LD_PRELOAD="$D/probe.so" AVP_SOFTWARE_TIMINGS=1 ./avp_pc --rom "$rom" --map-test "$D/void.avpm" --map-test-level 6 --map-test-no-enemies --map-test-x 32.5 --map-test-y 32.5 --map-test-heading 0

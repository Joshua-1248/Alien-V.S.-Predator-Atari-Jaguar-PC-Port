#!/bin/sh
# Run from SOURCE; requires own canonical retail ROM and configured build dir.
set -eu
rom=$1
build=$2
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
python3 - "$rom" "$out" <<'PY'
import gzip, hashlib, sys
from pathlib import Path
r=Path(sys.argv[1]).read_bytes(); out=Path(sys.argv[2])
assert len(r)==4194304 and hashlib.sha256(r).hexdigest()=='b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b'
off=0x2f8178
for i in range(240):
    tag=r[off:off+4]; n=int.from_bytes(r[off+4:off+8],'big'); end=off+8+n
    assert end<=len(r)
    if i in (191,192,193,194,195,196):
        assert tag in (b'NONE',b'GZIP')
        b=r[off+8:end]
        (out/f'file{i}.bin').write_bytes(gzip.decompress(b) if tag==b'GZIP' else b)
    off=(end+3)&~3
PY
for cc in gcc clang; do
    "$cc" -O2 -ffunction-sections -fdata-sections -Inew -I"$build/avp_port_source/include" -I"$build/avp_port_source/new" -I"$build/avp_port_source/new/pc_host/include" new/jaguar/avp_gpu/tests/test_tracker_foreground_r533.c new/jaguar/avp_gpu/tracker_brush.c new/jaguar/hw/cry.c "$build/avp_port_source/src/game/maze.c" -Wl,--gc-sections -lm -o "$out/test"
    "$out/test" "$out"
done

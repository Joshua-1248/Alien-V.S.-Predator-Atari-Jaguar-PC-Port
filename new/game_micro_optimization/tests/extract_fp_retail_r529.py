#!/usr/bin/env python3
"""Extract private test inputs from user's canonical retail ROM. Never distribute output."""
import argparse
import gzip
import hashlib
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('rom', type=Path)
p.add_argument('output', type=Path)
a = p.parse_args()
r = a.rom.read_bytes()
if len(r) != 4194304 or hashlib.sha256(r).hexdigest() != 'b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b':
    raise ValueError('Expected canonical retail Jaguar ROM')
a.output.mkdir(parents=True, exist_ok=True)
off = 0x2f8178
for i in range(240):
    tag = r[off:off+4].decode('ascii')
    n = int.from_bytes(r[off+4:off+8], 'big')
    end = off+8+n
    if end > len(r):
        raise ValueError('File outside ROM')
    if 133 <= i <= 184 and tag in ('GZIP', 'NONE'):
        data = r[off+8:end]
        if tag == 'GZIP':
            data = gzip.decompress(data)
        (a.output / f'{i:03}_{tag}.bin').write_bytes(data)
    off = (end+3)&~3

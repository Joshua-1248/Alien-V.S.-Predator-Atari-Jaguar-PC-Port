#!/usr/bin/env python3
"""Recover the original 13 April NONE aperture records from a private ROM."""
import argparse, hashlib, struct, zlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('rom',type=Path);p.add_argument('prototype_root',type=Path);a=p.parse_args()
b=a.rom.read_bytes();assert hashlib.sha256(b).hexdigest()=='d8ba67e023461f2fff51fcb16dbd2bb261045cf7c435fdf1208c24477daef586','ROM mismatch'
ids=(58,50,51,38,10,11,29,0,30,20,37,18,1);out=bytearray()
for i,id in enumerate(ids):
    assert struct.unpack_from('>HH',b,0x1028+4*i)==(id,64+i)
    pos=0x17a0c0+264*i;assert b[pos:pos+8]==b'NONE\0\0\1\0'
    out.extend(b[pos+8:pos+264])
assert len(out)==3328 and zlib.crc32(out)==0xa45f9604
folder=a.prototype_root/'1994-04-08'/'original_textures';folder.mkdir(parents=True,exist_ok=True)
(folder/'window_pairs_r889.bin').write_bytes(out)
print('PASS: 13 native window profiles, 3328 original bytes')

#!/usr/bin/env python3
"""Audit ring/contact command geometry, sequential phase stride and field cadence.
Does not infer distance or world position from destination pixels alone.
Accepts R538's saved trace as well as the R543 extended capture format.
"""
import argparse
import re
from pathlib import Path


def audit(path):
    records = []
    for line in Path(path).read_text().splitlines():
        if not line.startswith('field='):
            continue
        m = re.fullmatch(r'field=(\d+) index=(\d+) ((?:[0-9a-fA-F]{8} ){18}[0-9a-fA-F]{8})', line)
        if not m:
            raise ValueError(f'malformed command: {line}')
        records.append((int(m[1]), int(m[2]), [int(t, 16) for t in m[3].split()]))
    if any((a[0], a[1]) >= (b[0], b[1]) for a,b in zip(records, records[1:])):
        raise ValueError('non-increasing command order')
    rings, contacts = [], []
    for field, index, v in records:
        x, y = v[4] & 0xffff, v[4] >> 16
        if v[1] == 0x003c0080 and v[16:18] == [0xedededed]*2:
            if (x,y) != (24,115) or v[13] != 0:
                raise ValueError(f'unexpected ring origin/source at field {field}')
            rings.append((field, v[11]))
        elif v[1] == 0x00070008 and v[16:18] == [0xecececec]*2:
            source_x,source_y = v[13]&0xffff,v[13]>>16
            if source_y or source_x%8 or source_x>=64:
                raise ValueError(f'invalid authored contact cell at field {field}')
            contacts.append((field,x,y,source_x//8,v[11]))
    if not rings:
        raise ValueError('no ring commands observed')
    base=min(a for _,a in rings)
    if any((a-base)%960 or (a-base)//960>=8 for _,a in rings):
        raise ValueError('ring addresses do not fit an eight-frame 960-byte brush')
    # The minimum is a relative reference, not proof that the first frame is phase zero.
    phases=[(a-base)//960 for _,a in rings]
    deltas=[(b-a)%8 for a,b in zip(phases,phases[1:])]
    gaps=[b[0]-a[0] for a,b in zip(rings,rings[1:])]
    print(f'Commands: {len(records)}; ring passes: {len(rings)}; contact blits: {len(contacts)}')
    print('Ring footprint: 128x60 at (24,115); source stride: 960 bytes (address compatibility)')
    print(f'Observed distinct ring source offsets: {sorted(set(a-base for _,a in rings))}')
    print(f'Relative phase deltas modulo 8: {deltas}; field gaps: {gaps}')
    for f,x,y,phase,src in contacts:
        print(f'Contact field {f}: destination=({x},{y}), 8x7 source cell={phase}, source base={src:06x}')
    print('LIMIT: capture has no synchronized camera-space coordinates or nearest-distance mailbox; contact math not verified.')
    if len(set(phases))<8: print('LIMIT: full sweep cycle/wrap not observed.')
    if not contacts: print('LIMIT: no contact blits observed.')
    return rings,contacts

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('trace');a=p.parse_args();audit(a.trace)

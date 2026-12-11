#!/usr/bin/env python3
"""Verify private original ROM ZIPs against recovered prototype pack data."""
import argparse, csv, hashlib, json, struct, zipfile
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument('prototype_root',type=Path)
p.add_argument('alpha_zip',type=Path)
p.add_argument('october_zip',type=Path)
p.add_argument('april_zip',type=Path)
a=p.parse_args()

def sha(b): return hashlib.sha256(b).hexdigest()
def load(path, expected):
    with zipfile.ZipFile(path) as z:
        files=[i for i in z.infolist() if not i.is_dir()]
        assert len(files)==1,path
        b=z.read(files[0])
    assert sha(b)==expected,(path,sha(b))
    print(path.name,len(b),sha(b))
    return b
alpha=load(a.alpha_zip,'356ce0b13a8a303eceb18bc0a8975531243c279668c8220551d20f450af18352')
october=load(a.october_zip,'e09a69ed22c8239868bbc4220263047984e059c42e89bfb86cb24a63b8de58bd')
april=load(a.april_zip,'d8ba67e023461f2fff51fcb16dbd2bb261045cf7c435fdf1208c24477daef586')
root=a.prototype_root
assert (root/'1993-08-18/levels/level_01/aug_1993_original_map_block_32776.bin').read_bytes()==alpha[0x898f8:0x91900]
base=root/'1993-10-13/original_textures'
for t in json.loads((base/'SOURCE_INDEX.json').read_text())['textures']:
    b=(base/t['path']).read_bytes();s=int(t['rom_offset'],16)
    assert b==october[s:s+len(b)] and sha(b)==t['sha256']
base=root/'1994-04-08';counts={}
for name,category,expected in [('R30_ALL_103_ORIGINAL_EXIT_DESTINATIONS.tsv','exits',103),('R30_ALL_156_ORIGINAL_DOOR_ACCESS_RECORDS.tsv','access',156),('R30_ALL_927_ORIGINAL_ACTOR_PLACEMENTS.tsv','actors',927)]:
    rows=list(csv.DictReader((base/'gameplay_research'/name).open(),delimiter='\t'))
    assert len(rows)==expected
    for row in rows:
        b=bytes.fromhex(row['raw_hex']);s=int(row['rom_record_offset'],16);assert b==april[s:s+len(b)]
    counts[category]=len(rows)
for level in range(1,13):
    d=base/'levels'/f'level_{level:02d}';m=json.loads((d/'level.json').read_text())
    for name,key in [('native_descriptor_full.bin','original_68000_descriptor_rom_offset'),('panel_list_native.bin','original_panel_list_rom_offset')]:
        b=(d/name).read_bytes();s=int(m[key],16);assert b==april[s:s+len(b)],(level,name)
    b=(d/'maze_original_lz15_record.lz15').read_bytes();assert april.find(b)>=0,(level,'maze compressed record')
    assert sha(b)==m['maze_compressed_record_sha256']
    assert sha((d/'maze_64x64_8byte_cells.bin').read_bytes())==m['maze_decoded_sha256']
    # Independently match runtime pack's exit/access binary tables to native table roots.
    for name,table,step in [('exits_raw_records.bin',0x14c0,8),('access_raw_records.bin',0x1840,4)]:
        ptr=struct.unpack_from('>I',april,table+4*(level-1))[0];data=b''
        if ptr:
            s=ptr-0x802000
            while april[s:s+2]!=b'\0\0':data+=april[s:s+step];s+=step
        assert data==(d/'gameplay'/name).read_bytes(),(level,name)
textures=json.loads((base/'original_textures/texture_index.json').read_text())
for _,t in textures.items():
    b=(base/'original_textures/jp90'/Path(t['original_record']).name).read_bytes();s=int(t['rom_offset'],16)
    assert b==april[s:s+len(b)] and sha(b)==t['record_sha256']
print('PASS: Alpha maze, 7 October CRY16 pages, 12 April compressed mazes/descriptors/panel lists,',len(textures),'April JP90 records,',counts)

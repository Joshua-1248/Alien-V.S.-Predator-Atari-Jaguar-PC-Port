from pathlib import Path
import struct,zlib,hashlib,json,argparse
parser=argparse.ArgumentParser(description="Extract the verified 1993 prototype maps from user-owned ROMs")
parser.add_argument("alpha",type=Path);parser.add_argument("october",type=Path);parser.add_argument("output",type=Path)
args=parser.parse_args();root=args.output;a=args.alpha.read_bytes();o=args.october.read_bytes()

if hashlib.sha256(a).hexdigest()!="356ce0b13a8a303eceb18bc0a8975531243c279668c8220551d20f450af18352" or hashlib.sha256(o).hexdigest()!="e09a69ed22c8239868bbc4220263047984e059c42e89bfb86cb24a63b8de58bd":raise SystemExit("ROM revision mismatch")
# Source data retains original bytes. Runtime maps use shared engine header and canonical wall codes.
for group,r,folder,off,header,dim,start in [(2,a,'1993-08-18',0x898f8,8,64,(0xb8000,0x15b000,0x40000000)),(3,o,'1993-10-13',0x7dfa,6,8,(0x8000,0x8000,0))]:
 d=root/folder/'levels'/'level_01';d.mkdir(parents=True,exist_ok=True);raw=r[off:off+header+dim*dim*8];(d/'original_map_r880.bin').write_bytes(raw);cells=bytearray(raw[header:]);lut=bytearray([255]*512)
 if group==2:
  art=root/folder/'original_textures'/'jp90';art.mkdir(parents=True,exist_ok=True);p=0x41408
  for i in range(61):
   n=int.from_bytes(a[p+4:p+8],'big');rec=a[p:p+8+n];p+=8+n
   if i<51 and n:(art/f'JP90_{i:02}_original_record.jp90').write_bytes(rec)
   if i>=51:
    id=[2,5,34,35,4,32,43,6,42,7][i-51];(art/f'profile_{id:02}.bin').write_bytes(rec[8:])
  solid=[1,10,11,23,25,27,29,31,33,37,38,39,40,36,49,41];flats=[8,9,28,15,16,17,18,19,20,21,22,24,30,46,48,45,44,47];windows=[2,5,34,35];groups={3:windows,4:[4],5:[0],6:[32,43],7:[3],8:[26],9:[6,42],10:[6,42],11:[7],13:windows,14:windows,15:windows}
  for i in range(0,len(cells),8):
   for f in range(4):
    v=cells[i+f];c=v&127;t=c>>3
    if not c or t==12:cells[i+f]=0;continue
    id=solid[c-1] if 1<=c<=16 else groups[t][c&7];lut[v]=id
   for f in (4,5):
    v=cells[i+f]
    if v:lut[256+v]=flats[v-1]
 else:
  for i in range(0,len(cells),8):
   for f in range(4):
    v=cells[i+f]; c={1:1,2:2,0x20:24,0x30:32,0x40:0}[v];cells[i+f]=c
    if c:lut[c]={1:1,2:2,24:5,32:6}[c]
   assert cells[i+4]==cells[i+5]==1
   cells[i+4]=4;cells[i+5]=3;lut[260]=4;lut[259]=3
 # retain dims (native PC code already supports both)
 maze=struct.pack('>HHHH',dim,dim,2,0)+cells
 for name,data in [('maze_r880.bin',maze),('materials_r880.bin',lut)]: (d/name).write_bytes(data)
 idx=struct.pack('>4sHHIII',b'AVP2',dim,dim,*start)+struct.pack('>II',zlib.crc32(maze),zlib.crc32(lut));(d/'level_r880.avpi').write_bytes(idx)
 (d/'source_r880.json').write_text(json.dumps({'source_rom_sha256':hashlib.sha256(r).hexdigest(),'source_map_offset':hex(off),'source_map_sha256':hashlib.sha256(raw).hexdigest(),'start':start,'dimensions':[dim,dim],'art_ids':sorted(set(lut)-{255}),'limits':'original actors omitted, early door semantics not fully verified; October floor/ceiling interpretation not framebuffer-verified'},indent=2)+'\n')
 print(folder,dim,len(maze),sorted(set(lut)-{255}))

# a source SHA-256: 356ce0b13a8a303eceb18bc0a8975531243c279668c8220551d20f450af18352

# o source SHA-256: e09a69ed22c8239868bbc4220263047984e059c42e89bfb86cb24a63b8de58bd

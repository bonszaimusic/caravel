#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline self-test of tools/caravel_backup.py against a stand-in for the FORMAT 2 firmware's backup replies
(editor_backup.c: LIST version 2 with ids 0..7, GET with 7-bit packing). The project object is a real capsule
(pass its path: the firmware's own capture, 6144 bytes), the rest are empty or a minimal bank/settings object.
  python3 tools/caravel_backup_f2_selftest.py tests/format2_project_capsule.bin
"""
import struct,sys,tempfile,zlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import caravel_backup as cb

cap=Path(sys.argv[1]).read_bytes()
bank=struct.pack("<IHH",0x32425055,192,16)+bytes(16*192)
OBJ={0:cap,1:bytes(range(1,200))*2,2:cap,3:b"",4:b"",5:b"",6:bank,7:b""}

def blob(track,notes):
    body=struct.pack("<8BH2x",track,notes,2,1,0,1,3,1,512)+b"".join(struct.pack("<I",i*60|60<<18|100<<25) for i in range(notes))
    return struct.pack("<IHHI",0x504F4F4C,len(body),1,cb.fnv(body))+body
def with_springs(loops,*records):
    body=loops[12:]+b"".join(records)
    return struct.pack("<IHHI",0x504F4F4C,len(body),1,cb.fnv(body))+body
SPRING=bytes([0x11,3,31,5])+bytes(32)                       # track 2, PLAY's springs 1 and 3 in their row
LOOPS={16:with_springs(blob(1,128),SPRING),18:blob(0,3)}
for bad in (with_springs(blob(0,3),SPRING,SPRING),with_springs(blob(0,3),SPRING[:-1]),with_springs(blob(0,3),bytes([0x14])+SPRING[1:])):
    try:cb.validate_loops(bad);raise AssertionError("damaged ELASTIC record accepted")
    except ValueError:pass

class Fake:
    def __init__(s,loops=True):s.out=[];s.loops=loops;s.objects={**OBJ,**LOOPS};s.written=[];s.stage=None
    def drain(s):s.out=[]
    def send(s,m):
        body=bytes(m[len(cb.HDR):-1]);cmd=body[0];a=body[1:]
        def listing(ids):return bytes([2,0,len(ids)])+b"".join(bytes([k])+cb.u32(len(v))+cb.u32(zlib.crc32(v) if v else 0) for k in ids for v in [s.objects.get(k,b"")])
        if cmd==65:
            r=listing(list(OBJ)) if not a else listing(cb.LOOP_IDS) if s.loops else bytes([2,1,0])
        elif cmd==66:
            k=a[0];off=cb.r32(a[1:6]);n=a[6]|a[7]<<7;v=s.objects[k]
            r=bytes([k,0])+cb.u32(off)+bytes([n&127,n>>7])+cb.pack(v[off:off+n])
        elif cmd==67:
            op,k=a[0],a[1]
            if op==0:s.stage=bytearray()
            elif op==1:s.stage+=cb.unpack(a[7:])
            elif op==2:s.written.append((k,bytes(s.stage)))
            r=bytes([op,k,0])
        else:r=b""
        s.out.append(cb.HDR+bytes([cmd])+r+b"\xF7");return True
    def read(s,t):return s.out.pop(0) if s.out else None

c=cb.Client(Fake());cat=c.catalog()
assert c.fmt==2 and sorted(cat)==list(cb.IDS2) and cat[0][0]==6144
items={k:c.get(k,cat[k]) for k in cb.IDS2}
for k,v in items.items():
    assert v==OBJ[k],k
    cb.validate(k,v,2)
d=Path(tempfile.mkdtemp());f=d/"b.zip";cb.save_archive(f,items,2)
fmt,res=cb.load_archive(f);assert fmt==2 and res==OBJ
got={k:c.get(k,e) for k,e in c.loops().items()}
assert got==LOOPS
for v in got.values():cb.validate_loops(v)
cb.save_archive(f,{**items,**got},2);fmt,res=cb.load_archive(f);assert fmt==2 and res=={**OBJ,**LOOPS}
for k,v in got.items():c.put(k,v)
assert c.link.written==list(LOOPS.items())
assert cb.Client(Fake(loops=False)).loops() is None          # firmware before the loop objects
for bad in (LOOPS[16][:-1],LOOPS[18][:30]+bytes([LOOPS[18][30]^1])+LOOPS[18][31:]):
    try:cb.validate_loops(bad);raise AssertionError("damaged loop data accepted")
    except ValueError:pass
print("caravel_backup FORMAT 2 self-test: ok (catalog, 8 objects, loops, archive round trip)")

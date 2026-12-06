#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Python USB client against the real C backup handler (FORMAT 2) with a binary host bridge to a mock NOR; no MIDI port.
  backup_cli_test.py <backup_test binary>
"""
import sys,struct,subprocess,tempfile
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'tools'))
import caravel_backup as b
class Bridge:
 def __init__(self):self.p=subprocess.Popen([sys.argv[1],'--bridge'],stdin=subprocess.PIPE,stdout=subprocess.PIPE);self.puts=0
 def drain(self):pass
 def send(self,p):
  self.cmd=p[4];a=p[5:-1];self.puts+=self.cmd==67;self.p.stdin.write(bytes([self.cmd])+struct.pack('<H',len(a))+a);self.p.stdin.flush();return True
 def read(self,timeout):
  size=self.p.stdout.read(2)
  if len(size)!=2:raise ValueError('C bridge stopped')
  n=struct.unpack('<H',size)[0];return b.HDR+bytes([self.cmd])+self.p.stdout.read(n)+b'\xF7'
 def close(self):self.p.stdin.close();assert self.p.wait(timeout=10)==0
def refused(what,fn,match):
 try:fn()
 except ValueError as e:
  assert match in str(e),(what,str(e));print('refused:',what,'->',e)
 else:raise AssertionError(what+' accepted')
def sealed(cap,**field):                      # a capsule with a changed header field and correct hashes
 c=bytearray(cap)
 if 'version' in field:struct.pack_into('<I',c,4,field['version'])
 struct.pack_into('<I',c,16,b.fnv(bytes(c[32:])));struct.pack_into('<I',c,20,b.fnv(bytes(c[:20])));return bytes(c)
link=Bridge();c=b.Client(link)
try:
 def read(k):return c.get(k,c.catalog()[k])
 catalog=c.catalog();assert c.fmt==2 and tuple(sorted(catalog))==b.IDS2
 items={k:c.get(k,catalog[k]) for k in b.IDS2}
 for k,data in items.items():b.validate(k,data,2)
 work,slot=items[0],items[2]
 assert len(work)==len(slot)==6144 and struct.unpack_from('<I',slot,4)[0]==6
 assert work[32:]!=slot[32:] and not items[4] and not items[5]
 # slot PUT: both distinguishable projects into empty slots C and D
 c.put(4,slot);assert read(4)[32:]==slot[32:]
 c.put(5,work);assert read(5)[32:]==work[32:]
 assert read(2)==slot and read(0)[32:]==work[32:],'a slot import changed slot A or WORK'
 print('ok: slot PUT+GET C and D, bodies equal, slot A and WORK unchanged')
 # WORK PUT: there and back
 c.put(0,slot);got=read(0);b.validate(0,got,2);assert got[32:]==slot[32:],sum(x!=y for x,y in zip(got[32:],slot[32:]))
 c.put(0,work);assert read(0)[32:]==work[32:]
 print('ok: WORK PUT+GET, slot A content then the previous working project, bodies equal')
 with tempfile.TemporaryDirectory() as d:
  file=Path(d)/'backup.zip';b.save_archive(file,items,2);assert b.load_archive(file)==(2,items)
  file.write_bytes(b'broken archive')
  try:b.load_archive(file)
  except b.zipfile.BadZipFile:print('refused: corrupt ZIP')
  else:raise AssertionError('Corrupt ZIP accepted')
 corrupt=bytearray(slot);corrupt[200]^=1;corrupt=bytes(corrupt)
 native=slot[32:32+3840]
 for k in (0,2):
  refused(f'client: corrupt capsule, id {k}',lambda:b.validate(k,corrupt,2),'Invalid')
  refused(f'client: native-only, id {k}',lambda:b.validate(k,native,2),'Invalid')
  for v in (1,2,3,4,5):refused(f'client: version {v} label, id {k}',lambda:b.validate(k,sealed(slot,version=v),2),'Invalid')
 # the same, and old lengths, sent to the real handler: refused, and no object changes
 before=c.catalog()
 cases=[('corrupt capsule',corrupt,'commit'),('native-only',native,'begin'),('7200 bytes',slot+bytes(1056),'begin'),('10000 bytes',slot+bytes(3856),'begin')]
 cases+=[(f'version {v} label',sealed(slot,version=v),'commit') for v in (1,2,3,4,5)]
 for k in (0,2,4):
  for name,data,stage in cases:
   refused(f'device: {name}, id {k}',lambda:c.put(k,data),f'PUT {stage}')
   assert c.catalog()==before,f'{name} changed an object (id {k})'
 assert read(0)[32:]==work[32:] and read(2)==slot and read(4)[32:]==slot[32:]
 print(f'ok: Python client / C handler, FORMAT 2 ({link.puts} PUT requests)')
finally:link.close()

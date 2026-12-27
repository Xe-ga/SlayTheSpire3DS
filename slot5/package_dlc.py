
from pathlib import Path
import hashlib,os
os.chdir(Path(__file__).resolve().parents[1])
import subprocess,struct,shutil
out=Path('build/hermit-cia')
root=out/'fs'
root.mkdir(parents=True,exist_ok=True)
shutil.copyfile('slot5/hermit.pack',root/'hermit.pack')
makerom=os.environ.get('MAKEROM') or shutil.which('makerom') or 'build/bootstrap/tools/makerom.exe'
rsf=out/'hermit.rsf'
rsf.write_text("""BasicInfo:
  Title: Hermit
  CompanyCode: "00"
  ProductCode: "CTR-M-SS3D"
TitleInfo:
  UniqueId: 0xF53D1
  Category: AddOnContents
Option:
  UseOnSD: true
  FreeProductCode: true
  MediaFootPadding: false
  EnableCrypt: false
RomFs:
  RootPath: build/hermit-cia/fs
""")
cia=out/'StS3D-The-Hermit-DLC.cia'
def run(*args):
 result=subprocess.run([makerom,*args],capture_output=True,text=True)
 print((result.stdout+result.stderr)[-460:])
 if result.returncode:raise SystemExit(result.returncode)

run('-f','cia','-target','t','-o',cia,'-rsf',rsf,'-dlc','-major','1','-minor','0','-micro','0')
d=cia.read_bytes()
a,_,_,c,t,m,_,s=struct.unpack_from('<IHHIIIIQ',d)
p1=((a+63)&~63)+((c+63)&~63)
p2=p1+((t+63)&~63)
p3=p2+((m+63)&~63)
content=d[p3:p3+s]
for pos in (p1+0x1dc,p2+0x18c):
 assert struct.unpack_from('>Q',d,pos)[0]==0x0004008c0f53d100
assert struct.unpack_from('>HH',d,p2+0x1dc)==(1024,1)
assert struct.unpack_from('>H',d,p2+0xb08)[0]==0
assert hashlib.sha256(content).digest()==d[p2+0xb14:p2+0xb34]
assert content[0x100:0x104]==b'NCCH'
assert struct.unpack_from('<Q',content,0x118)[0]==0x0004008c0f53d100
assert struct.unpack_from('<I',content,0x180)[0]==0 and not any(content[0x1a0:0x1ac])
assert len(list(root.iterdir()))==1 and (root/'hermit.pack').read_bytes() in content
print('Verified data-only Hermit DLC',len(d),hashlib.sha256(d).hexdigest())

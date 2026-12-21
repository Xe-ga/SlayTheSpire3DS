"""Check fresh output against a known-good developer build, ignoring zlib byte differences."""
from pathlib import Path
import struct,sys,hashlib,re
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT))
from HOME.verify import content,check_exefs,check_launch
from artpack import textures

def validate(cia,baseline=None):
    folder=ROOT/'HOME/Orbit'
    if baseline is None:
        baseline=ROOT/'StS3D-1.0.1-HOME-Orbit.cia'
        if not baseline.exists():baseline=ROOT/'StS3DS 1.0.1.cia'
    known=content(baseline)
    image=content(cia)
    actual=check_exefs(image,folder)
    check_launch(image,actual)
    expected=check_exefs(known,folder)
    assert all(actual[k]==v for k,v in expected.items())
    assert image[0x118:0x120]==known[0x118:0x120]
    def art_bytes(rom):
        start=rom.index(b'ART7',struct.unpack_from('<I',rom,0x1b0)[0]*512)
        size=struct.unpack_from('<I',rom,start+8)[0]
        return rom[start:start+size]
    reference=art_bytes(known)
    built=art_bytes(image)
    names={int(n):k for k,n in re.findall(r' +(\w+)=(\d+),',(ROOT/'source/art_ids.h').read_text())}
    diff=[]
    for i,(auth,new) in enumerate(zip(textures(reference),textures(built),strict=True)):
        assert auth[:4]==new[:4] and auth[-1]==new[-1],i
        if auth[-2]!=new[-2]:diff.append(names.get(i,str(i)))
    # Superseded event pages use the re-paginated JOIN_TXT slots. The fallback
    # Defect thumbnail is rendered with the current rig's idle phase.
    pages=(ROOT/'source/story_pages.h').read_text()
    used={i for x,c in re.findall(r'\{(\d+),(\d+)\}',pages) for i in range(int(x),int(x)+int(c))}
    ids={k:i for i,k in names.items()}
    assert all(x=='DEFECT_IDLE' or (ids[x] not in used and ids['JOIN_'+x] in used) for x in diff),diff[:30]
    print('Texture slots checked',i+1,'different pixels',len(diff))
    files=sorted(p for p in (ROOT/'romfs').rglob('*') if p.is_file() and p.name!='art.bin')
    for p in files:assert p.read_bytes() in image,p
    print('Exact ancillary resources',len(files),'executable, banner and icon identical')
    print('Verified',cia,hashlib.sha256(cia.read_bytes()).hexdigest())
if __name__=='__main__':validate(*map(Path,sys.argv[1:]))

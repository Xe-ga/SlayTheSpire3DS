"""Preserve the original icon aspect and the numeric IDs of existing assets."""
from pathlib import Path
from PIL import Image,ImageOps
from spine_source import atlas

LEGACY="strength dexterity weak vulnerable frail artifact entangle noDraw anger flameBarrier doubleTap barricade berserk brutality combust corruption darkembrace evolve noPain firebreathing juggernaut rupture platedarmor regen thorns ritual intangible burst buffer armor demonForm split malleable thievery sporeCloud reactive modeShift sharpHide noBlock magnet mayhem sadistic panache the_bomb confusion vigor flex shackle retain carddraw accuracy afterImage blur cExplosion choke defenseNext doubleDamage energized_green envenom fumes infiniteBlades nightmare phantasmal poison thousandCuts tools wraithForm ai amplify bias echo focus heatsink lockon loop rebound repair static_discharge storm hello draw".split()
def icons():
    parts=atlas(Path("powers"),"powers")
    keys={k[3:] for k in parts if k.startswith("48/")}
    assert set(LEGACY)<=keys
    for key in LEGACY+sorted(keys-set(LEGACY)):
        source=parts['48/'+key]
        crop=source.crop(source.getbbox())
        yield "POW_"+key,ImageOps.pad(crop,(28,28),Image.Resampling.LANCZOS,color=(0,0,0,0))

def append_art(images,compact=False):
    import re,zlib
    from artpack import HEADER,ENTRY,gpu_texture
    header=Path("source/art_ids.h")
    text=header.read_text().split('    ART_COUNT=')[0]
    ids={k:int(n) for k,n in re.findall(r' +(\w+)=(\d+),',text)}
    source=Path("romfs/art.bin")
    data=source.read_bytes()
    magic,count,total,boot=HEADER.unpack_from(data)
    assert magic==b'ART7' and total==len(data) and count==max(ids.values())+1
    parts=[]
    for i in range(count):
        off,n,*dims=ENTRY.unpack_from(data,HEADER.size+ENTRY.size*i)
        parts.append((off,n,dims,data[off:off+(n&0x7fffffff)]))
    for name,im in images:
        _,(w,h,W,H,pix)=gpu_texture(im,*im.size)
        if compact:
            p=pix.view('<u4').reshape(-1)
            pix=(((p>>16)&0xf000)|((p>>12)&0xf00)|((p>>8)&0xf0)|((p>>4)&15)).astype('<u2')
        raw=zlib.compress(pix,6)
        if name not in ids:
            ids[name]=len(parts)
            text+=f'    {name}={len(parts)},\n'
            parts.append((total+len(parts),))
        i=ids[name]
        assert parts[i][0]>=boot
        parts[i]=(parts[i][0],len(raw)|(int(compact)<<31),(w,h,W,H),raw)
    start=HEADER.size+ENTRY.size*len(parts)
    entries=[None]*len(parts)
    blocks=[]
    for i in sorted(range(len(parts)),key=lambda j:parts[j][0]):
        _,n,dims,raw=parts[i]
        entries[i]=ENTRY.pack(start,n,*dims)
        blocks.append(raw)
        start+=len(raw)
    blob=HEADER.pack(magic,len(parts),start,boot+ENTRY.size*(len(parts)-count))+b''.join(entries+blocks)
    assert len(blob)==start
    tmp=Path("build/power.new")
    tmp.write_bytes(blob)
    tmp.replace(source)
    header.write_text(text+f'    ART_COUNT={len(parts)}\n'+'};\n')
    print('textures',len(parts))
if __name__=='__main__':append_art(icons())

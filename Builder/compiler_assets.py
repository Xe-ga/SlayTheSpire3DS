"""Assemble the texture ABI used by the compiled engine, including historical IDs."""
from pathlib import Path
import json,re,struct,zlib
import numpy as np
from PIL import Image

def render_icons():
    from raster import render
    data=Path('romfs/rig.bin').read_bytes()
    def chunk(i):
        off,size,raw=struct.unpack_from('<III',data,8+12*i)
        b=zlib.decompress(data[off:off+size])
        assert len(b)==raw
        return b
    for i in range(45,70):
        W,H=struct.unpack_from('<II',chunk(2*i),20)
        y,x=np.indices((H,W))
        idx=((y//8)*(W//8)+x//8)*64
        for k in range(3):idx+=((x>>k&1)+2*(y>>k&1))<<(2*k)
        sheet=np.frombuffer(chunk(2*i+1),np.uint8).reshape(-1,4)[idx][:,:,::-1]
        triangles=np.frombuffer(Path(f'build/rigs/{i}.tri').read_bytes(),'<f4').reshape(-1,8)
        im=render(triangles,sheet)
        im.crop(im.getbbox()).save(f'build/rigs/{i}.png')

def finish(packed,ids):
    print('@71|fonts',flush=True)
    import artpack, scene_pack, watcher_assets, modes_art29, heart_assets
    import room_assets, event_languages, faces27
    layout=Path('layout.h').read_text()
    ref={name:int(slot) for name,slot in re.findall(r' +(\w+)=(\d+),',layout)}
    meta=json.loads(Path('textures.json').read_text())
    assert max(ref.values())+1==len(meta)
    mapped=[None]*len(meta)
    mapped[:47]=packed[:47]
    for name,n in ids.items():
        if name in ref:mapped[ref[name]]=packed[n]
    packed.clear()
    def emit(name,im,*args):
        if name not in ref:return
        n=ref[name]
        w,h,_=meta[n]
        mapped[n]=artpack.gpu_texture(im,w,h)[1]
    def add(images):
        for name,img in images:emit(name,img)
    # The portrait strip and map controls used to be applied as incremental patches.
    from card_art import card_art
    from catalog import generate
    for i,(r,p) in enumerate(generate()[0]):
        if i<368:continue
        for j,key in enumerate(faces27.names(i)):
            emit(key,card_art(r,'gray',False,j==1))
    from items import relics
    from PIL import ImageOps
    from card_art import trim
    for i,row in enumerate(relics[175:]):
        emit('EXTRA27_'+str(i),ImageOps.pad(trim(room_assets.fetch('relics/'+row[-1])),(64,64),Image.Resampling.LANCZOS))
    for name,file in [('TURN_IDLE','endTurnButton'),('TURN_LIT','endTurnButtonGlow')]:
        emit(name,room_assets.fetch('ui/topPanel/'+file+'.png').crop((6,70,250,186)))
    event_languages.bake_pages(emit,[],page_ids=ref)
    scene_pack.bake(emit=add)
    print('@74|assets',flush=True)
    add(watcher_assets.assets())
    add(modes_art29.build())
    add(heart_assets.pack())
    Path('source/art_ids.h').write_text(layout)
    # Old, unused pages may be present in the ABI. Never shift a live slot.
    missing=[key for key,i in ref.items() if mapped[i] is None]
    if missing:print('unmapped',len(missing),missing[:50],flush=True)
    for key in missing:
        assert key.startswith('TXT_'),key
        emit(key,Image.new('RGBA',(1,1)))
    boot=[32]+[ref[key] for key in ('FONT','SLATE','GLOW','PAD_A','PAD_B','PAD_X','PAD_Y','BANNER','ENABLED0','ENABLED1','ENABLED2','DISABLED0','DISABLED1','DISABLED2')]
    offset=16+16*len(meta)
    with open('romfs/art.bin','wb') as out:
        out.seek(offset)
        entries=[None]*len(meta)
        for j,i in enumerate(boot+[n for n in range(len(meta)) if n not in boot]):
            if j%1000==0:print('@%d|assets'%(75+j//1000),flush=True)
            if j==len(boot):menu=out.tell()
            w,h,W,H,tex=mapped[i]
            assert [w,h]==meta[i][:2],(i,w,h,meta[i])
            compact=meta[i][2]
            if compact:
                p=tex.view('<u4').reshape(-1)
                tex=(((p>>16)&0xf000)|((p>>12)&0xf00)|((p>>8)&0xf0)|((p>>4)&15)).astype('<u2')
            data=zlib.compress(tex,6)
            assert 0<len(data)<=600000
            entries[i]=artpack.ENTRY.pack(out.tell(),len(data)|(compact<<31),w,h,W,H)
            out.write(data)
            mapped[i]=None
        total=out.tell()
        out.seek(0)
        out.write(artpack.HEADER.pack(b'ART7',len(meta),total,menu))
        out.writelines(entries)
    print(len(meta),'textures',total,flush=True)

if __name__=='__main__':render_icons()

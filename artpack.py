"""Indexed GPU-native textures, separately deflated to allow random access."""
import struct,zlib
from pathlib import Path
HEADER=struct.Struct('<4sIII')
ENTRY=struct.Struct('<II4H')

def write_archive(packed,ids):
    assert len(packed)==47+len(ids)
    boot=[32]+[ids[key] for key in ('FONT','SLATE','GLOW','PAD_A','PAD_B','PAD_X','PAD_Y','BANNER','ENABLED0','ENABLED1','ENABLED2','DISABLED0','DISABLED1','DISABLED2')]
    order=boot+[i for i in range(len(packed)) if i not in boot]
    offset=HEADER.size+len(order)*ENTRY.size
    entries=[None]*len(order)
    chunks=[]
    script_end=ids['SCRIPT0']+sum(k.startswith('SCRIPT') for k in ids)
    for i in order:
        compact=ids['BLANK0']<=i<script_end or i<31 or ids['POSE0_0_0']<=i<=ids['ROOM_ORB_OPEN'] or ids['MINI0']<=i<ids['COST_BADGE'] or ids['PLUSFACE0']<=i<ids['ITEM0']
        w,h,W,H,data=packed[i]
        if compact:
            p=data.view('<u4').reshape(-1)
            data=(((p>>16)&0xf000)|((p>>12)&0xf00)|((p>>8)&0xf0)|((p>>4)&15)).astype('<u2')
        chunk=zlib.compress(data,6)
        assert 0<len(chunk)<=600000
        entries[i]=ENTRY.pack(offset,len(chunk)|(int(compact)<<31),w,h,W,H)
        chunks.append(chunk)
        offset+=len(chunk)
    start=sum(map(len,chunks[:len(boot)]))+HEADER.size+len(order)*ENTRY.size
    with open('build/art.new','wb') as f:
        f.write(HEADER.pack(b'ART7',len(order),offset,start))
        f.writelines(entries)
        f.writelines(chunks)
    print(f'{len(order)} images, archive {offset}, menu {start} bytes')
    Path('build/art.new').replace('romfs/art.bin')

def textures(data):
    magic,n,total,boot=HEADER.unpack_from(data)
    assert magic==b'ART7' and total==len(data) and boot<total
    end=HEADER.size+n*ENTRY.size
    spans=[]
    for i in range(n):
        off,size,w,h,W,H=ENTRY.unpack_from(data,HEADER.size+i*ENTRY.size)
        compact=size>>31
        size&=0x7fffffff
        spans.append((off,off+size))
        assert 0<w<=W<=1024 and not W&(W-1) and 0<h<=H<=1024 and not H&(H-1)
        raw=zlib.decompress(data[off:off+size])
        assert len(raw)==W*H*(2 if compact else 4)
        yield w,h,W,H,raw,compact
    for a,b in sorted(spans):
        assert a==end
        end=b
    assert end==total and any(b==boot for _,b in spans)


from PIL import Image
import numpy as np
def gpu_texture(im,w,h):
    im=im.resize((w,h),Image.Resampling.LANCZOS)
    W,H=[max(8,1<<(n-1).bit_length()) for n in (w,h)]
    rgba=np.pad(np.array(im),((0,H-h),(0,W-w),(0,0)),mode='edge')
    y,x=np.indices((H,W))
    index=((y//8)*(W//8)+x//8)*64
    for k in range(3): index+=((x>>k&1)+2*(y>>k&1))<<(2*k)
    tiled=np.empty((W*H,4),dtype=np.uint8)
    tiled[index]=rgba[:,:,::-1]
    return im,(w,h,W,H,tiled)


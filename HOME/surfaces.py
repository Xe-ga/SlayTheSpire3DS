"""Pack the original tower and card UVs alongside prelit colour ramps."""
from PIL import Image, ImageDraw
import zlib, sys, re
from pathlib import Path
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))

def rgb(s): return tuple(bytes.fromhex(s))
def grad(row,t):
    t=max(0,min(.999999,t))*(len(row)-1)
    n=int(t)
    return tuple(round(a+(b-a)*(t-n)) for a,b in zip(row[n],row[n+1]))

# colour ramps for the carved stone, bronze, clouds, light and card edges
ramps = [list(map(rgb,r.split())) for r in (
    '121124 25223c 343454 535273 726985 c37a72 f8a05c',
    '301633 672c35 a7512b e8893d ffae50 ffdf85 fffbd2',
    '251831 443053 705078 856284 b97a8b ed9483 ffc795 ffeec2',
    '3d1a36 7a293a b64336 ed5731 ff872a ffc23e ffe483 fff9be',
    '14172f 243053 3b4576 586098 798cc0 92cddd e6fff5',
    '100f23 2a1e37 48314b 91514a c6794d ffa250 ffe57d',
    '390c22 811c15 df3621 ff851d ffde4c fffea0 fffff4',
    '12263a 144357 277588 5baeb3 b5f0da fffff1',
)]
def ramp(k,t):
    return ((2+251*max(0,min(t,1)))/256,(196+k*8)/256)
def face(n,u,v):
    return ((64*(n%4)+1+62*u)/256,(96*(n//4)+1+94*v)/256)

def atlas(path,universal=False):
    im=Image.new('RGB',(256,256))
    d=ImageDraw.Draw(im)
    for k,pal in enumerate(ramps):
        for x in range(256):
            d.line((x,192+8*k,x,199+8*k),grad(pal,(x-2)/251))
    from spine_source import atlas as regions
    from card_art import card_layer, trim, card_art
    from artpack import HEADER, ENTRY
    ids=dict(re.findall(r' +(\w+)=(\d+),',Path("source/art_ids.h").read_text()))
    # Deswizzle the actual RGBA4/8 textures from the handheld resource pack.
    def card(name):
        with open("romfs/art.bin","rb") as f:
            f.seek(HEADER.size+int(ids[name])*ENTRY.size)
            off,size,w,h,W,H=ENTRY.unpack(f.read(ENTRY.size))
            f.seek(off)
            raw=zlib.decompress(f.read(size&0x7fffffff))
        y,x=np.indices((h,w))
        index=((y//8)*(W//8)+x//8)*64
        for k in range(3):index+=((x>>k&1)+2*(y>>k&1))<<(2*k)
        if size>>31:
            arr=np.frombuffer(raw,dtype='<u2')[index]
            rgba=np.dstack([((arr>>n)&15)*17 for n in (12,8,4,0)]).astype('uint8')
        else:
            rgba=np.frombuffer(raw,dtype='uint8').reshape(-1,4)[index][:,:,::-1]
        return Image.fromarray(rgba)
    for i,name in enumerate(('MINI15','MINI189','MINI219','WF48')):
        if universal:
            key=('demon_form','wraith_form','echo_form','deva_form')[i]
            color=('red','green','blue','purple')[i]
            portrait=card_art(dict(asset=key,type='POWER',rarity='RARE'),color,portrait_only=True)
        else:
            portrait=card(name)
        place(im,portrait,(i*64,0,64,96),'#362235')
    place(im,trim(card_layer('card_back')),(0,96,64,96),'#552f42')
    title=regions(Path('title'),'title')
    # Upper and lower shafts are mapped separately, taper compensated in UVs.
    place(im,title['mg3Top'].crop((252,166,352,1139)),(64,96,64,96))
    place(im,title['mg3Bot'].crop((246,0,359,450)),(128,96,64,96))
    place(im,title['mg3Top'].crop((185,125,423,221)),(192,96,64,32))
    place(im,trim(title['midCloud9']),(192,128,64,32),'#764a61')
    place(im,trim(title['topCloud3']),(192,160,64,32),'#51334b')
    if universal:
        # The upper 64x8 strip of the unused sky tile holds a second cloud ramp.
        dusk=list(map(rgb,'fff5a4 ffbd65 fc8057 e25d51 a64b59 733c59 543457 483351 846182 e79184'.split()))
        for i in range(64):
            d.line((192+i,128,192+i,135),grad(dusk,i/63))
    im.save(path)
def place(dst,region,rect,base='#312237'):
    x,y,w,h=rect
    tile=region.convert('RGBA').resize((w,h),Image.Resampling.LANCZOS)
    ImageDraw.Draw(dst).rectangle((x,y,x+w-1,y+h-1),fill=base)
    dst.paste(tile,(x,y),tile)
if __name__=='__main__':atlas('HOME/Enamel.png')

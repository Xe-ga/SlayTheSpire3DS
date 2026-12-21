"""Rebuild the portrait strip using the same JAR as catalog.py. No image service needed."""
from catalog import generate
from items import relics
from card_art import card_art,trim
from power_assets import append_art
from PIL import Image,ImageOps
from card_source import io,jar
from pathlib import Path
from collections import Counter
import re
L=Image.Resampling.LANCZOS
def names(i):
    if i>=368:return ['CURSE27_'+str(2*(i-368)+n) for n in range(2)]
    if i>=282:return ['WF'+str((i-282)*3+n) for n in range(3)]
    if 267<=i<270 or i>=280:
        return ['ROOM_'+k+str(i-267 if i<270 else i-277) for k in ('BASE','PLUS','BLANK')]
    return [k+str(i if i<270 else i-3) for k in ('MINI','PLUSFACE','BLANK')]
def color(i):
    return 'red' if i<75 else 'green' if 115<=i<190 else 'blue' if 191<=i<266 else 'purple' if 282<=i<357 else 'gray'
def build():
    seen=set()
    rows,_=generate()
    for i,(r,p) in enumerate(rows):
        variants=names(i)
        for j,key in enumerate(variants):
            assert key not in seen
            seen.add(key)
            plus=j==1 and i<368
            face=card_art(p if plus else r,color(i),plus,j==len(variants)-1)
            yield key,face.resize((96,128),L)
    for i,entry in enumerate(relics[175:]):
        src=Image.open(io.BytesIO(jar.read('images/relics/'+entry[-1]))).convert('RGBA')
        yield 'EXTRA27_'+str(i),ImageOps.pad(trim(src),(64,64),L)
    print(len(rows),'card pictures,',len(seen),'variants')

    from ui_strings import add_fonts
    chars,widths=[list(map(int,line.split('{')[1].split('}')[0].split(','))) for line in Path("source/glyphs.h").read_text().splitlines()]
    n=int(Path('source/font_pages.h').read_text().split()[2])
    new=[]
    def emit(name,im,w,h):
        new.append((name,im))
    add_fonts(emit,chars[:n],widths[:n])
    yield from new
if __name__=='__main__':
    append_art(build(),compact=True)

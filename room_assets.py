"""Extend the existing ROMFS in place without renumbering the combat textures."""
from pathlib import Path
import re,io
from PIL import Image,ImageOps
from card_source import jar
from event_languages import build,bake_pages,keys,legacy_events
def fetch(path):
    return Image.open(io.BytesIO(jar.read("images/"+path))).convert("RGBA")
def graphics():
    names="matchAndKeep spinTheWheel liarsGame bgShrooms blacksmith dead knowingSkull sensoryStone weMeetAgain designer2 colosseum nloth facelessTrader ghost vampires drugDealer cursedTome mindBloom selfNote".split()
    assert len(names)==len(keys)-legacy_events
    for i,key in enumerate(names):
        if key=="dead":
            im=fetch("characters/ironclad/corpse.png")
            im=ImageOps.pad(im.crop(im.getbbox()),(180,180),color=(12,17,24,255))
        else:
            im=fetch("events/"+key+(".png" if key=="bgShrooms" else ".jpg"))
            if key=="bgShrooms":im.alpha_composite(fetch("events/fgShrooms.png"))
        yield "ALT_ROOM"+str(i),ImageOps.fit(im,(160,160),Image.Resampling.LANCZOS)
    im=fetch("events/wheel.png")
    yield "PRIZE_WHEEL",ImageOps.pad(im.crop(im.getbbox()),(224,224),Image.Resampling.LANCZOS)
    for i,k in enumerate("mushroom tongs nlothsGift clericFace serpentHead gremlinMask nloth cultistMask mutagen bloom necronomicon codex enchiridion".split()):
        im=fetch("relics/"+k+".png")
        yield "ALT_ITEM"+str(i),ImageOps.pad(im.crop(im.getbbox()),(52,52),Image.Resampling.LANCZOS)
    yield from unlock_items()
def unlock_items():
    for i,k in enumerate(('omamori','blueCandle','duvuDoll')):
        im=fetch('relics/'+k+'.png')
        yield "UNLOCK_ITEM"+str(i),ImageOps.pad(im.crop(im.getbbox()),(52,52),Image.Resampling.LANCZOS)
def special_faces():
    from catalog import generate
    from card_art import card_art
    rows,_=generate()
    for j,(r,_) in enumerate(rows[267:270]+rows[280:282]):
        for i,kind in enumerate(('BASE','PLUS','BLANK')):
            yield 'ROOM_'+kind+str(j),card_art(r,'gray',i==1,i==2)

def paper_sheets():
    # Middle sheets have a translucent export border. Sample solid interior rows
    # before rescaling and crossfade only those rows into the next sheet.
    from PIL import Image
    previous=None
    for i,key in enumerate(('mapTop','mapMid','mapMid2','mapMid','mapBot')):
        im=fetch('ui/map/'+key+'.png').crop((235,0,1685,1080 if i==4 else 1072))
        if i and i<4:im.alpha_composite(fetch('ui/map/mapBlend.png').crop((235,0,1685,512)),(0,240))
        if previous is not None:
            blend=Image.new('L',(1,100))
            blend.putdata([round(255*(1-y/99)) for y in range(100)])
            im.paste(previous,(0,0),blend.resize((1450,100)))
        previous=im.crop((0,im.height-6,1450,im.height)).resize((1450,100))
        yield 'SCROLL'+str(i),im.resize((360,256),Image.Resampling.LANCZOS)
def controls():
    from card_art import card_layer
    for name,path,w,h in [('WHEEL_PIN','events/wheelArrow',54,42),('WHEEL_FLICK','events/spinButton',65,52),
                          ('ROOM_FRAME','ui/event/imgFrame',140,140),('ROOM_ON','ui/event/enabledButton',308,32),
                          ('ROOM_OFF','ui/event/disabledButton',308,32),('ROOM_BACK','',62,84)]:
        im=fetch(path+".png") if path else card_layer('card_back')
        yield name,im.crop(im.getbbox()).resize((w,h),Image.Resampling.LANCZOS)
    im=fetch('ui/map/legend2.png')
    im=im.crop(im.getbbox())
    # Preserve the aspect ratio of the rolled ends, extend the plain center only.
    for idx,(a,b,h) in enumerate([(0,82,21),(82,419,122),(419,511,23)]):
        yield 'LEGEND_PAPER'+str(idx),im.crop((0,a,430,b)).resize((106,h),Image.Resampling.LANCZOS)
def refresh_faces_and_scripts():
    from power_assets import append_art
    from ui_strings import add_fonts
    chars,widths=[list(map(int,line.split('{')[1].split('}')[0].split(','))) for line in Path("source/glyphs.h").read_text().splitlines()]
    n=int(Path('source/font_pages.h').read_text().split()[2])
    new=[]
    def emit(name,im,w,h):
        new.append((name,im))
    add_fonts(emit,chars[:n],widths[:n])
    new.extend(special_faces())
    new.extend(controls())
    new.extend(paper_sheets())
    append_art(new)
if __name__=="__main__":
    if 'JOIN_TXT_' in Path('source/art_ids.h').read_text():
        from event_pack import generate
        generate()
        raise SystemExit
    from power_assets import append_art
    build()
    ids={k:int(v) for k,v in re.findall(r"(\w+)=(\d+)",Path("source/art_ids.h").read_text())}
    new=list(graphics())
    size=ids.get("ALT_ROOM0",ids["ART_COUNT"])
    slots=[None]*(size-47+len(new))
    def emit(name,im,w,h):
        if name in ids:assert ids[name]==len(slots)+47
        new.append((name,im))
        slots.append(name)
    bake_pages(emit,slots,ids)
    append_art(new)
    refresh_faces_and_scripts()

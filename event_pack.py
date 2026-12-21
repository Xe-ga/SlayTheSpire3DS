"""Assemble localized branches from the strings supplied with the game."""
import json, re, unicodedata
from pathlib import Path
from event_languages import read,keys,languages

def fragments(code):
    src=read(code)
    for i,key in enumerate(keys):
        if not key:continue
        opts=src[key]['OPTIONS']
        assert len(opts)<=18
        for j,part in enumerate(opts):
            # Do not trim spaces at the boundary of two interpolation fragments.
            part=unicodedata.normalize("NFC",part)
            part=part.replace('【','[').replace('】',']').replace('［','[').replace('］',']')
            part=re.sub(r'\bNL\b',' ',part).replace('~','').replace('@','').replace('\u200b','')
            yield f'!e{i}.{j}',re.sub(r'\s+',' ',part) or ' '

def story_parts(key,d):
    # A single visible paragraph can consist of several entries in events.json.
    d=list(d)
    def join(*idx):return ' '.join(d[i] for i in idx if i<len(d))
    if key=='Big Fish':d[4]=join(4,5)
    if key=='The Joust':
        d[2],d[3]=join(2,4),join(3,4)
        d[5:9]=[join(w,t) for w in (5,6) for t in (7,8)]
    if key=='Accursed Blacksmith':d[4]=join(2,4)
    if key=='Dead Adventurer':
        for i in (3,4,5):d[i]=join(2,i,6)
        d[6]=join(10)
    if key=='Bonfire Elementals':
        for i in range(3,8):d[i]=join(2,i)
    if key=='Knowing Skull':
        for i in range(4,7):d[i]=join(i,2)
    if key=='WeMeetAgain':
        for i in range(1,4):d[i]=join(i,5)
    if key=='Colosseum':d[1]=d[1]+' '+d[2]+'4200'+d[3]
    return d

def generate():
    from event_languages import build,bake_pages
    from ui_strings import add_fonts
    from power_assets import append_art
    from room_assets import fetch
    from PIL import Image
    build()
    ru=dict(fragments('rus'))
    rows=[]
    for i in range(len(keys)):
        rows.append('{'+','.join(json.dumps(ru.get(f'!e{i}.{j}',""),ensure_ascii=False) for j in range(18))+'}')
    Path('source/event_options.h').write_text('static const char *const ruOption[EVENT_COUNT][18]={\n'+',\n'.join(rows)+'};\n',encoding='utf8')
    ids={k:int(v) for k,v in re.findall(r' +(\w+)=(\d+),',Path('source/art_ids.h').read_text())}
    new=[]
    def emit(name,im,w,h):
        if name not in ids:ids[name]=max(ids.values())+1
        new.append((name,im))
    # Extra scripts need not be adjacent to the older font sheets in ROMFS.
    chars,widths=[list(map(int,line.split('{')[1].split('}')[0].split(','))) for line in Path("source/glyphs.h").read_text().splitlines()]
    n=int(Path('source/font_pages.h').read_text().split()[2])
    add_fonts(emit,chars[:n],widths[:n])
    scripts=[name for name,im in new]
    for i,key in enumerate(('endTurnButton','endTurnButtonGlow')):
        im=fetch('ui/topPanel/'+key+'.png').crop((6,70,250,186))
        im=im.resize((122,58),Image.Resampling.LANCZOS)
        emit(('TURN_IDLE','TURN_LIT')[i],im,122,58)
    # Reuse the cached pages when possible. A changed paragraph can occupy
    # more pages than before, so resolve the new texture ids after pagination.
    def save_story(name,im,w,h):
        emit(name,im,w,h)
    bake_pages(save_story,[],page_ids=ids)
    from room_assets import special_faces,unlock_items
    new.extend(unlock_items())
    new.extend((name,im) for name,im in special_faces() if name.endswith('4'))
    append_art(new)
    print('Fonts',len(scripts),'textures refreshed',len(new))
if __name__=='__main__':generate()

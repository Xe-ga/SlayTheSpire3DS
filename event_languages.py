"""Compile event prose from the supplied desktop localization files."""
import json,re,struct,unicodedata
from pathlib import Path
pageFonts={'vie':'NotoSans-Regular.ttf','tha':'CSChatThaiUI.ttf','jpn':'NotoSansCJKjp-Medium.otf','jpn2':'NotoSansCJKjp-Medium.otf','kor':'GyeonggiCheonnyeonBatangBold.ttf','zhs':'NotoSansMonoCJKsc-Regular.otf','zht':'NotoSansCJKtc-Medium.otf'}
keys="Big Fish|The Cleric|Shining Light|World of Goop|Living Wall|Scrap Ooze|Purifier|Transmorgrifier|Upgrade Shrine||Back to Basics|Beggar|The Joust|Forgotten Altar|Masked Bandits|Golden Wing|Duplicator|Lab|The Woman in Blue|The Library|Falling|The Moai Head|Winding Halls|Mysterious Sphere|SecretPortal|Golden Idol|Golden Shrine|The Mausoleum|Tomb of Lord Red Mask|Fountain of Cleansing|Bonfire Elementals|Nest|Addict".split('|')
legacy_events=len(keys)
keys+="Match and Keep!|Wheel of Change|Liars Game|Mushrooms|Accursed Blacksmith|Dead Adventurer|Knowing Skull|SensoryStone|WeMeetAgain|Designer|Colosseum|N'loth|FaceTrader|Ghosts|Vampires|Drug Dealer|Cursed Tome|MindBloom|NoteForYourself".split('|')
languages="rus eng deu fra spa ita ptb pol ukr tur dut fin nor epo ind srb srp gre vie tha jpn jpn2 kor zhs zht".split()
names="Русский|English|Deutsch|Français|Español|Italiano|Português|Polski|Українська|Türkçe|Nederlands|Suomi|Norsk|Esperanto|Indonesia|Srpski|Српски|Ελληνικά|Vietnamese|Thai|Japanese|Japanese 2|Korean|Chinese (S)|Chinese (T)".split('|')
def clean(s,styled=False):
    s=unicodedata.normalize('NFC',s)
    s=re.sub(r'\bNL\b' if styled else r'#[a-zA-Z]|[~@]|\bNL\b',' ',s)
    s=s.translate(str.maketrans({'’':"'",'“':'"','”':'"','„':'"','…':'...','–':'-','‘':"'",'​':'','－':'-'}))
    return " ".join(s.split())
def read(lang):
    from event_translations import patch
    return patch(lang,json.loads((Path('../localization')/lang/'events.json').read_text(encoding='utf-8-sig')))
def build():
    from event_pack import story_parts
    folder=Path('romfs/lang')
    folder.mkdir(exist_ok=True)
    letters=set("".join(names))
    reference=read('eng')
    for lang in languages:
        data=read(lang)
        parts=[]
        for key in keys:
            loc=data.get(key,{})
            orig=reference.get(key,{})
            entries=[loc.get('NAME','') ]+story_parts(key,loc.get('DESCRIPTIONS',[]))
            base=[orig.get('NAME','') ]+story_parts(key,orig.get('DESCRIPTIONS',[]))
            for i in range(11):
                s=clean((entries[i] if i<len(entries) else '') or (base[i] if i<len(base) else ''),i>0 and lang not in pageFonts)
                if lang not in pageFonts:letters.update(s)
                parts.append(s.encode()+bytes(1))
        assert max(map(len,parts))<4096
        start=4+4*len(parts)
        offsets=[]
        for value in parts:
            offsets.append(start)
            start+=len(value)
        blob=b'EV01'+struct.pack('<%dI'%len(parts),*offsets)+b''.join(parts)
        (folder/(lang+'.bin')).write_bytes(blob)
        if lang in ('eng','rus'):
            Path('build/ev_'+lang+'.inc').write_text(','.join(str(x) for x in blob))
    def strings(items):return ','.join(json.dumps(x,ensure_ascii=False) for x in items)
    Path('source/languages.h').write_text('#define LANG_COUNT %d\nstatic const char *const langCodes[]={%s},*const langNames[]={%s};\n'%(len(names),strings(languages),strings(names)),encoding='utf8')
    return sorted(ord(ch) for ch in letters if ord(ch)>126)
if __name__=='__main__':
    chars=build()
    print(len(chars)+95,"".join(map(chr,chars)))

def bake_pages(asset,ids,existing=None,page_ids=None):
    """Cache variable-width prose at the device's native resolution."""
    from PIL import ImageFont,Image,ImageDraw
    rows=[]
    for code,name in pageFonts.items():
        fontPath=next(Path('../font').rglob(name))
        small=ImageFont.truetype(str(fontPath),16 if code=='tha' else 13,layout_engine=ImageFont.Layout.BASIC)
        big=ImageFont.truetype(str(fontPath),17,layout_engine=ImageFont.Layout.BASIC)
        data=Path('romfs/lang/'+code+'.bin').read_bytes()
        offsets=struct.unpack_from('<%dI'%(len(keys)*11),data,4)
        widths={}
        def wrap(text,font,limit):
            if font is big:return [text]
            lines=[]
            while text:
                w=0;space=0;end=0
                for ch in text:
                    if ch not in widths:widths[ch]=font.getlength(ch)
                    w+=widths[ch]
                    if w>limit-3 and not unicodedata.combining(ch):break
                    end+=1
                    if ch==' ':space=end
                if end<len(text) and space and code in ('vie','kor'):end=space
                end=max(1,end)
                lines.append(text[:end].rstrip())
                text=text[end:].lstrip()
            return lines
        table=[]
        for index,off in enumerate(offsets):
            text=data[off:data.index(0,off)].decode()
            if not text:table.append((0,0));continue
            title=index%11==0
            font=big if title else small
            w,h=(352,26) if title else (228,128)
            lines=wrap(text,font,w)
            first=47+len(ids)
            if page_ids is not None:
                prefix='TXT_'+code+'_'+str(index)+'_'
                count=(len(lines)+6)//7
                first=page_ids.get(prefix+'0',0)
                if not first or any(page_ids.get(prefix+str(i))!=first+i for i in range(count)):
                    prefix="JOIN_"+prefix
                    first=page_ids.get(prefix+'0',max(page_ids.values())+1)
                if keys[index//11] not in ('Big Fish','The Joust','Dead Adventurer','WeMeetAgain','Bonfire Elementals','Accursed Blacksmith','Colosseum','Knowing Skull'):
                    table.append((first,count))
                    continue
            if existing is not None and index<legacy_events*11:
                table.append((existing['TXT_'+code+'_'+str(index)+'_0'],(len(lines)+6)//7))
                continue
            for page in range(0,len(lines),7):
                image=Image.new("RGBA",(w,h))
                for i,line in enumerate(lines[page:page+7]):
                    if not line:continue
                    tile=Image.new("RGBA",(max(w,round(font.getlength(line))+16),38))
                    ImageDraw.Draw(tile).text((3,25),line,font=font,anchor="ls",fill="#ffcd66" if title else "#fff3d6")
                    if not tile.getbbox():continue
                    l,t,r,b=tile.getbbox()
                    ink=tile.crop((l,t,r,b))
                    if ink.width>w:ink=ink.resize((w,ink.height),Image.Resampling.LANCZOS)
                    y=i*18+(21 if title else 14)-(25-t)
                    image.alpha_composite(ink,(0,max(0,min(y,h-ink.height))))
                asset((prefix if page_ids is not None else 'TXT_'+code+'_'+str(index)+'_')+str(page//7),image,w,h)
            table.append((first,(len(lines)+6)//7))
        rows.append('{'+','.join('{%d,%d}'%t for t in table)+'}')
    Path('source/story_pages.h').write_text('#define TEXT_LANGS %d\nstatic const struct StoryPage {unsigned short first,count;} storyArt[][%d]={\n'%(len(languages)-len(rows),len(keys)*11)+',\n'.join(rows)+'};\n')

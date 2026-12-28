import json, re, ast
from pathlib import Path
from event_languages import languages,clean
def source(f):return Path('source',f).read_text(encoding='utf-8-sig')
def load(code,kind):
    f=Path('../localization')/code/(kind+'.json')
    return json.loads(f.read_text(encoding='utf-8-sig')) if f.exists() else {}
def names(kind):
    return {r['NAME'].lower():k for k,r in load('rus',kind).items() if 'NAME' in r}
def pairs(blob):
    return [ast.literal_eval('('+a+','+b+')') for a,b in re.findall(r'\{\s*("(?:[^"\\]|\\.)+"),\s*("(?:[^"\\]|\\.)*")',blob)]
cards=pairs(source('catalog.inc'))
relics,potions=(source('data.c').split('const RelicDef RELICS[]=')[1].split('#include "items.inc"')[0]+source('items.inc')).split('const PotionDef')
# The optional pack has its own bilingual table, separate from 25 base languages.
relics,potions=(pairs(items.split('// Hermit pack')[0]) for items in (relics,potions))
enemies=re.findall(r'\{\s*"([^"]+)"',source('data.c').split("const EnemyDef ENEMIES[]=")[1]+source('beyond_defs.inc')+source('city_defs.inc'))
def strings():
    seen=set()
    for f in ('menu.inc','opening.inc','draft33.inc','modes28.inc','submenu.inc','item_hints.inc','collection.inc','main.c','browser.inc','commerce.inc','event_story.inc','events.inc','event_labels.inc','side_rooms.inc','minigames.inc','game.h','fx.inc','cards.c','notices.inc','status.inc','glossary.inc','orb_ui.inc','rig_lab.inc'):
        # HAS_TEXT arguments are search fragments, never rendered labels.
        blob=re.sub(r'HAS_TEXT\("[^"]+"\)','',source(f))
        for s in re.findall(r'"((?:[^"\n\\]|\\.)*)"',blob):
            if not re.search('[а-яА-ЯёЁ]',s) or s in seen:continue
            seen.add(s);yield f,s

import struct,unicodedata
from functools import lru_cache
load=lru_cache(maxsize=None)(load)
english=json.loads(Path('ui_en.json').read_text(encoding='utf8'))
def norm(s):
    return clean(s).replace('*','').replace(' ',' ').replace('…','...').replace('[E]','E')
def rich_description(s):
    # clean() removes the source formatting markers. Insert the inline glyph afterwards.
    return re.sub(r'\[[RGBPE]\]', '@', clean(s).replace('*',''))
def key(s):return re.sub('[^a-z0-9]','',s.lower())
def parallel(a,b):
    if isinstance(a,str) and isinstance(b,str):
        aa,bb=a.split(' NL '),b.split(' NL ')
        if len(aa)==len(bb):
            for x,y in zip(aa,bb):
                if len(key(x))>=3 and '%' not in y and not re.search(r'[0-9]',y):
                    yield key(x),norm(y)
    if isinstance(a,dict) and isinstance(b,dict):
        for k in a.keys()&b.keys():yield from parallel(a[k],b[k])
    if isinstance(a,list) and isinstance(b,list):
        for x,y in zip(a,b):yield from parallel(x,y)
def item_desc(entry,ru,k):
    a=entry.get('DESCRIPTIONS',[])
    if not a:return ''
    if k=="Ring of the Serpent":return rich_description(" ".join(a[:2]))
    if k in ("Cursed Key","Ectoplasm","Runic Dome","Sozu","Velvet Choker","Busted Crown","Fusion Hammer","Coffee Dripper"):
        prefix=2 if k=="Velvet Choker" else 1
        if len(a)>prefix:a=[a[prefix]+" "+a[0]]+a[1:prefix]
    ru={"Boot":"4","Happy Flower":"3","Tiny Chest":"4","Eternal Feather":"5 3","Letter Opener":"5",
        "Ornamental Fan":"4","Torii":"5","Tiny House":"50 5","Runic Cube":"1","Velvet Choker":"6"}.get(k,ru)
    out=a[0]
    nums=iter(re.findall(r'\d+',ru))
    for i,x in enumerate(a[1:]):
        if out.rstrip().endswith(('.','!','。','！','?')) or i>=4:break
        if out.endswith(('#b','#y','#r','#g')) or (x.startswith((' ','%','。','.')) and not out.endswith(' ')):
            out+=next(nums,'')
        out+=x
    if out.endswith("#b"):out+=next(nums,"")
    return rich_description(out).replace(' .','.')
ascension_labels=re.findall(r'"([^"]+)"',source("menu.inc").split("diffLabels[]={",1)[1].split("};",1)[0])[1:]
assert len(ascension_labels)==20
def mapping(code):
    from event_languages import keys
    lookup={}
    for table in ('ui','keywords','powers','orbs'):
        for k,v in sorted(parallel(load('eng',table),load(code,table))):
            if v:lookup.setdefault(k,v)
    if code=='eng':lookup={}
    tr={}
    for s,en in english.items():
        pre=re.match(r'^(?:[ABXYLR] +| *)',en)[0]
        token=key(en[len(pre):])
        ref={'volume':'mastervolume','back':'return','start':'embark','fast':'fastmode'}.get(token,token)
        v=lookup.get(ref,'') if '%' not in en else ''
        tr[s]=pre+v if v and len(v)<max(14,2*len(en)) else en
    for codekey,rname,body in zip(('Defect','Silent','Ironclad','Watcher'),('Дефект','Безмолвная','Латоносец','Созерцательница'),('Боевой автомат','Охотница','Последний из','Слепая монахиня')):
        row=load(code,'characters').get(codekey) or load('eng','characters')[codekey]
        tr[rname]=norm(row['NAMES'][0])
        tr[next(s for s in english if s.startswith(body))]=norm(row['TEXT'][0])
    intro=[s for f,s in strings() if f=='events.inc']
    start=intro.index(next(s for s in intro if s.startswith('С потолка')))
    for s,k in zip(intro[start:start+32],filter(bool,keys)):
        row=load(code,'events').get(k) or load('eng','events').get(k,{})
        tr[s]=norm((row.get('DESCRIPTIONS') or ['...'])[0]) or '...'
    m=names('monsters')
    m.update(zip('слизень|красная вошь|гремлин-ноб|червь|синий работорговец|красный работорговец|грибной зверь|кислотный слизень|большой слизень|злой гремлин|гремлин-защитник|гремлин-вор|шипастый слизень|зелёная вошь|гексагост|тёмный|гигантская голова|копьё шпиля|птица|вымогатель|мистик|змеиное растение|снекко|книга ударов|вожак гремлинов|бронзовый автомат|факел|птица на земле|остряк|бронзовая сфера'.split('|'),'AcidSlime_S FuzzyLouseNormal GremlinNob JawWorm SlaverBlue SlaverRed FungiBeast AcidSlime_M AcidSlime_L GremlinWarrior GremlinTsundere GremlinThief SpikeSlime_M FuzzyLouseDefensive Hexaghost Darkling GiantHead SpireSpear Byrd Mugger Healer SnakePlant Snecko BookOfStabbing GremlinLeader BronzeAutomaton TorchHead Byrd BanditChild BronzeOrb'.split()))
    for name in enemies:
        k=m[name.lower()]
        entry=load(code,'monsters').get(k) or load('eng','monsters')[k]
        tr[name]=norm(entry['NAME'])
    for table,entries in [('relics',relics[:-3]),('potions',potions)]:
        ids=names(table)
        ids.update(dict(zip('горящая кровь|сумка подготовки|песочные часы|флакон крови|мешок шариков|швартовая утка'.split('|'),['Burning Blood','Bag of Preparation','Mercury Hourglass','Blood Vial','Bag of Marbles','HornCleat'])))
        for name,desc in entries:
            k=ids[name.lower()]
            base=load('eng',table)[k]
            row=load(code,table).get(k) or base
            tr[name]=norm(row.get('NAME') or base['NAME'])
            msg=item_desc(row,desc,k) or item_desc(base,desc,k)
            if 'DEPRECATED' in msg or not msg:msg=tr[name]
            tr[desc]=msg
    ids=names('cards')
    total=len(cards)//2
    for j,(name,desc) in enumerate(cards):
        k=ids[cards[j%total][0].lower()]
        base=load('eng','cards')[k]
        row=load(code,'cards').get(k) or base
        plus=j>=total and cards[j-total][0]!=name
        tr[name]=norm(row.get('NAME') or base['NAME'])+('+' if plus else '')
        text=(row.get('UPGRADE_DESCRIPTION') if plus else None) or row.get('DESCRIPTION') or base['DESCRIPTION']
        text=rich_description(text)
        if k=='Fire Breathing':
            # Three older card tables still describe the pre-rework power.
            if code=='nor':text='Når du trekker et statuskort eller en forbannelse, gjør !M! skade på alle fiender.'
            if code=='gre':text='Όταν τραβάς κάρτα Κατάστασης ή Κατάρας, κάνε !M! ζημιά σε όλους τους εχθρούς.'
            if code=='ind':text=norm('!M!'.join(load(code,'powers')[k]['DESCRIPTIONS']))
            assert text.count('!M!')==1,code
            if not plus:
                tr['Огненное дыхание   %d всем при доборе статуса или проклятия']=tr[name]+'   '+text.replace('!M!','%d')
        tr['@'+str(j)]=text
        tr.setdefault(desc,text)
    if code!='eng':
        # Match the actual options and dictionary entries by ID rather than
        # translating the visible sentence fragments independently.
        entries=load(code,'keywords').get('Game Dictionary',{})
        help_keys={'Меняет силу Молнии':'FOCUS','Первая сфера':'EVOKE','Эта цель получает':'LOCK_ON','Атаки наносят цели':'VULNERABLE','Атаки ослабленного':'WEAK','В начале хода цель':'POISON','Каждая единица':'STRENGTH','Меняет количество':'DEXTERITY','Каждый отдельный':'INTANGIBLE','Один заряд':'ARTIFACT','Бесплатная атака':'SHIV','Карта статуса. Наносит':'BURN','Карта статуса. Занимает':'WOUND','Выбранные карты остаются':'RETAIN','Поглощает урон':'BLOCK','Попадает в стартовую':'INNATE','Сгорает, если':'ETHEREAL','Карта уходит в стопку':'EXHAUST','Эту карту нельзя':'UNPLAYABLE'}
        help_keys.update({'Удваивает урон ваших':'WRATH','При выходе даёт':'CALM','Даёт 3 энергии и утраивает':'DIVINITY','Посмотрите верхние карты':'SCRY','Карта остаётся в руке':'RETAIN'})
        for start,keyword in help_keys.items():
            desc=entries.get(keyword,{}).get('DESCRIPTION')
            if desc:tr[next(s for s in english if s.startswith(start))]=norm(desc)
        loc=load(code,'characters')
        def line(seq,i):
            return norm(seq[i]).strip('[]【】 ') if i<len(seq) else ''
        neow=loc.get('Neow Reward',{})
        txt=neow.get('TEXT',[])
        for source,index in [('Заменить карту',4),('Улучшить карту',3),('Удалить карту',2),('Первые три боя   /   У врагов 1 ОЗ',28)]:
            tr[source]=line(txt,index) or tr[source]
        for src,idx in [('Выбрать карту',0),('Случайная редкая карта',1),('Получить 3 зелья',5),
                        ('Обычная реликвия',6),('Убрать 2 карты',10),('Редкая реликвия',11),
                        ('Выбрать редкую карту',12),('Преобразовать 2 карты',15),('Получить проклятие',20),
                        ('Выбрать бесцветную карту',30),('Редкая бесцветная карта',31)]:
            value=line(txt,idx)
            if value and '%' not in value:tr[src]=value
        if len(txt)>29:
            for src,a,b,num in [('Получить 250 золота',13,14,'250'),('Потерять %d макс. ОЗ',17,18,'%d'),('Потерять %d ОЗ',21,29,'%d')]:
                if '%' not in txt[a]+txt[b]:tr[src]=' '.join((line(txt,a),num,line(txt,b))).strip()
        if len(txt)>9 and '%' not in txt[7]:
            tr['Получить %d макс. ОЗ']=line(txt,7)+' %d'
            tr['Получить 100 золота']=line(txt,8)+' 100 '+line(txt,9)
        for source in ('Отдать ядро','Отдать Кольцо змеи','Отдать Горящую кровь'):
            k=source+'   /   Реликвия босса'
            tr[k]=line(neow.get('UNIQUE_REWARDS',[]),0) or tr[k]
        tr['Выбирай...']=line(loc.get('Neow Event',{}).get('TEXT',[]),7) or tr['Выбирай...']
        def choice(room,idx):
            seq=load(code,'events').get(keys[room],{}).get('OPTIONS',[])
            return norm(seq[idx]) if idx<len(seq) else ''
        for src,room,idx in [('Приземлиться',20,1),('Направить силу',20,3),('Ударить',20,5),('Уйти',20,7),('В бой',14,1)]:
            match=re.match(r'[\[【]([^\]】]+)',choice(room,idx))
            if match and '%' not in match[1]:tr[src]=match[1]
        for src,room,idx in [('Забыть карту',4,0),('Улучшить все Удары и Обороны',10,1),('Отдать всё золото',14,0),('Сделать копию карты',16,0),('Осмотреть три зелья',17,0),('Читать   /   1 карта из 20',19,0),('Открыть   /   Бой за редкую реликвию',23,0),('Войти   /   Сразу к боссу',24,0),('Забрать Золотого идола',25,0),('Убежать   /   Травма',25,2),('+275 золота   /   Сожаление',26,2),('Надеть маску   /   +222 золота',28,0),('Удалить все проклятия',29,0),('Пожертвовать карту',30,2),('Обменять идола на Кровавого идола',13,0),('Осквернить   /   Гниение',13,6),('Коробка   /   Реликвия и Сожаление',0,4)]:
            msg=choice(room,idx)
            if msg and len(msg)<=52 and '%' not in msg:tr[src]=msg
        for src,idx in [('Играть',1),('Выход',8),('Настройки',12),('Продолжить',4)]:
            tr[src]=line(load(code,'ui').get('MenuButton',{}).get('TEXT',[]),idx) or tr[src]
    tr.update(json.loads(Path('ui_native.json').read_text(encoding='utf8')).get(code,{}))
    from event_languages import clean
    for name,index,src in [('Cultist',0,'МОЮ СИЛУ НЕ ПРЕВЗОЙТИ!'),('Cultist',1,'ТЕБЕ ЗДЕСЬ НЕ МЕСТО!'),('Looter',0,'Отдавай золотишко!'),('Looter',3,'Спасибо за денежки, хе-хе')]:
        lines=load(code,'monsters').get(name,{}).get('DIALOG',[])
        if len(lines)>index and lines[index]:tr[src]=clean(lines[index])
    tr['Возвышение']=tr['Возвышение'].lstrip('-–— ')
    mods=load(code,'run_mods')
    for src,k in zip(('Наследство','Блеск','Полёт','Смертоносность','Двоичный код','Терминал'),
                     ('Heirloom','Shiny','Flight','Lethality','Binary','Terminal')):
        if mods.get(k,{}).get('NAME'):tr[src]=clean(mods[k]['NAME'])
    levels=load(code,'ui').get('AscensionModeDescriptions',{}).get('TEXT',[])
    for src,level in zip(ascension_labels,levels):
        description=re.sub(r'^\s*\d+[.、:)]?\s*','',clean(level))
        if description:tr[src]=description
    tr['Карта']="Карта|Map|Karte|Carte|Mapa|Mappa|Mapa|Mapa|Мапа|Harita|Kaart|Kartta|Kart|Mapo|Peta|Mapa|Мапа|Χάρτης|Bản đồ|แผนที่|マップ|マップ|지도|地图|地圖".split('|')[languages.index(code)]
    for name in ('Potion Tip','Relic Tip'):
        src=clean(load('rus','tutorials')[name]['TEXT'][0])
        tr[src]=clean(load(code,'tutorials')[name]['TEXT'][0]) or english[src]
    base=load('rus','tutorials')['Main Tutorial']['TEXT']
    tips=load(code,'tutorials').get('Main Tutorial',{}).get('TEXT',[])
    for src,dst in zip(base,tips):
        if dst:tr[clean(src)]=clean(dst)
    messages=load(code,'ui').get('SingleCardViewPopup',{}).get('TEXT',[])
    if len(messages)>11 and messages[11]:tr['Недостаточно энергии.']=clean(messages[11])
    orb_data=load(code,'orbs')
    tr['Слот для сфер']=orb_data['Empty']['NAME']
    tr['Зарядите сферу, чтобы заполнить этот слот.']=clean(orb_data['Empty']['DESCRIPTION'][0])
    for orb_id,passive,evoke in (
        ('Lightning','В конце хода наносит %d урона случайному врагу.','При разрядке наносит %d урона случайному врагу.'),
        ('Frost','В конце хода даёт %d защиты.','При разрядке даёт %d защиты.'),
        ('Dark','В конце хода накапливает ещё %d урона.','При разрядке наносит %d урона врагу с наименьшим запасом ОЗ.')):
        parts=orb_data[orb_id]['DESCRIPTION']
        first,second=('%d'.join(parts)).split('NL',1)
        tr[passive],tr[evoke]=clean(first),clean(second)
        assert all(re.findall(r'%[a-zA-Z%]?',tr[q])==['%d'] for q in (passive,evoke)),code
    plasma=orb_data['Plasma']['DESCRIPTION']
    first,second=('%d'.join(plasma)).split('NL',1)
    if code in ('ukr','tha','srb','srp'):
        first={'ukr':'На початку ходу +[B].','tha':'ตอนเริ่มเทิร์น ได้รับ [B]','srb':'Na početku poteza +[B].','srp':'На почетку потеза +[B].'}[code]
    tr['В начале хода даёт %d энергии.']=clean(first.replace('[B]','%d '+tr['Энергия'])).replace(' .','.')
    tr['При разрядке даёт %d энергии. Фокус не влияет на Плазму.']=clean(second.replace('[B]',tr['Энергия'])).replace(' .','.')
    assert all(re.findall(r'%[a-zA-Z%]?',tr[q])==['%d'] for q in ('В начале хода даёт %d энергии.','При разрядке даёт %d энергии. Фокус не влияет на Плазму.')),code
    link=load(code,'powers')['Life Link']
    tr['Канал жизни. Воскрешается через 2 хода с 50%% ОЗ, если другие враги живы.']=clean(link['NAME']+'. '+link['DESCRIPTIONS'][0]).replace('%','%%')
    tr['Восстановление...']=clean(load(code,'monsters')['Darkling']['DIALOG'][0])
    tr['Этот враг ещё не пробудился...']=clean(load(code,'powers')['Unawakened']['DESCRIPTIONS'][0])
    tr['Молнии поражают всех противников']=clean(load(code,'powers')['Electro']['DESCRIPTIONS'][0])
    # DailyScreen contains the original offline title, countdown and launch action.
    # Keep local-only prompts separate from the server leaderboard wording.
    daily=load(code,'ui').get('DailyScreen',{}).get('TEXT',[])
    if len(daily)>7:
        for label,index,limit in [('Забег дня',0,21),('До смены',7,14),('A  В путь',4,20)]:
            phrase=norm(daily[index]).strip().rstrip(':')
            if phrase and len(phrase)<=limit and not any(c in phrase for c in '%#[]'):
                tr[label]=('A  ' if index==4 else '')+phrase
    mods=load(code,'run_mods')
    if not mods:
        from card_source import jar
        try:mods=json.loads(jar.read('localization/'+code+'/run_mods.json').decode('utf-8-sig'))
        except KeyError:mods={}
    for label,k in [('Блеск','Shiny'),('Двоичный код','Binary'),('Разноцветье','Diverse'),('Наследство','Heirloom'),
                    ('Лепра','Terminal'),('Смертоносность','Lethality'),('Полёт','Flight')]:
        name=norm(mods.get(k,{}).get('NAME',''))
        if name and len(name)<=16 and not any(c in name for c in '%#[]'):tr[label]=name
    # Keep the localized labels and details paired with the packed rule order.
    ids='Allstar|Specialized|Chimera|Insanity|Colorless Cards|Time Dilation|Uncertain Future|Vintage|Cursed Run|DeadlyEvents|Midas|Night Terrors|Red Cards|Green Cards|Blue Cards|Purple Cards|Hoarder|ControlledChaos|Elite Swarm|Draft|SealedDeck'.split('|')
    for array,field in [('ruleNames','NAME'),('ruleTips','DESCRIPTION')]:
        rows=re.findall(r'"([^"]+)"',Path('source/modes28.inc').read_text(encoding='utf8').split(array+'[RULE_COUNT]={')[1].split('};')[0])
        assert len(rows)==12+len(ids)
        for label,k in zip(rows[12:],ids):
            localized=norm(mods.get(k,{}).get(field,''))
            tr[label]=localized or english[label]
    from event_pack import fragments
    tr.update(fragments(code))
    from event_controls import localize
    localize(tr,code)
    if code not in ('eng','rus'):
        # Fill only the port's English fallback. Prefer localized game text.
        extra=json.loads(Path(__file__).with_name('port_ui').joinpath(code+'.json').read_text(encoding='utf8'))
        for src,dst in extra.items():
            if src in english and tr.get(src)==english[src]:
                assert dst.strip() and '\0' not in dst, (code,src)
                tr[src]=dst
    tr['X  Титры']='X  '+tr['Титры']
    tr['A  Пауза']='A  '+tr['Пауза']
    tr['A  Продолжить']='A  '+tr['Продолжить']
    from dimensional_strings import labels
    tr.update(labels(code))
    from heart_strings import labels as heart_labels
    tr.update(heart_labels(code))
    return tr
def hashed(s):
    h=2166136261
    for ch in s.encode():h=(h^ch)*16777619&0xffffffff
    return h
def compile_ui():
    from credits_pack import credit_glyphs
    allchars=credit_glyphs()
    for code in languages[1:]:
        tr=mapping(code)
        for s,v in english.items():
            assert re.findall(r'%[+08]*[sduX%]',s)==re.findall(r'%[+08]*[sduX%]',tr[s]),(code,s,tr[s])
        pairs=sorted((hashed(s),v) for s,v in tr.items() if s and v)
        assert len(set(h for h,v in pairs))==len(pairs)
        blob=bytearray(b'UI01'+struct.pack('<I',len(pairs)))
        texts=bytearray();offsets={}
        for h,v in pairs:
            if v not in offsets:
                offsets[v]=8+8*len(pairs)+len(texts)
                allchars.update(v)
                texts.extend(v.encode()+b'\0')
            blob+=struct.pack('<II',h,offsets[v])
        blob.extend(texts)
        assert len(blob)<262144,(code,len(blob))
        Path('romfs/lang/'+code+'.ui').write_bytes(blob)
        Path('build/'+code+'-ui.json').write_text(json.dumps(tr,ensure_ascii=False,indent=1),encoding='utf8')
    return allchars
if __name__=='__main__':print('Glyphs',len(compile_ui()))

def add_fonts(asset,letters,width):
    from PIL import Image,ImageFont,ImageDraw,ImageFilter
    from event_languages import pageFonts
    fonts={k:ImageFont.truetype(str(next(Path('../font').rglob(file))),22) for k,file in pageFonts.items()}
    extra=sorted(set(map(ord,compile_ui()))-set(letters))
    Path('source/font_pages.h').write_text('#define EXTRA_FIRST '+str(len(letters))+'\n#define EXTRA_CELLS 224\n')
    for i,v in enumerate(extra):
        if i%224==0:page=Image.new('RGBA',(512,512))
        ch=chr(v)
        k='kor' if 0xac00<=v<=0xd7af else 'tha' if 0xe00<=v<=0xe7f else 'jpn' if v>=0x3000 else 'vie'
        f=fonts[k]
        advance=min(27,max(6,int(f.getlength(ch)+2)))
        tile=Image.new('L',(32,36))
        ImageDraw.Draw(tile).text((4,26),ch,font=f,anchor='ls',fill=255)
        cell=Image.new('RGBA',tile.size,'#100d16')
        cell.putalpha(tile.filter(ImageFilter.MaxFilter(3)))
        cell.paste('white',(0,0,32,36),tile)
        page.paste(cell,(i%16*32,(i%224)//16*36))
        letters.append(v);width.append(advance)
        if i%224==223 or i==len(extra)-1:asset('SCRIPT'+str(i//224),page,512,512)
    with Path('source/font_pages.h').open('a') as header:
        scripts=','.join('SCRIPT'+str(i) for i in range((len(extra)+223)//224))
        header.write('#define SCRIPT_IDS {'+scripts+'}\n')
    Path('source/glyphs.h').write_text('static const unsigned int chars[]={'+','.join(map(str,letters))+'};\nstatic const unsigned char advances[]={'+','.join(map(str,width))+'};\n')

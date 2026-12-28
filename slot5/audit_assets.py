"""Run from Slot5 after pack.py. Read the user's local Downfall package, emit metadata only."""
import collections, csv, io, json, re, shutil, struct, subprocess, sys, zlib
from pathlib import Path
from PIL import Image
from java_meta import z, read, meta

out=Path(sys.argv[1]) if len(sys.argv)>1 else Path("build/asset-check")
out.mkdir(exist_ok=True,parents=True)
prefix='hermitResources/'
names=[n[len(prefix):] for n in z.namelist() if n.startswith(prefix) and not n.endswith('/')]
assert len(names)==len(set(names))
code={n[7:-6]:z.read(n) for n in z.namelist() if n.startswith("hermit/") and n.endswith(".class")}
runtime="\n".join(p.read_text('utf8') for p in Path('source').iterdir() if p.suffix in ('.inc','.c') and p.name!='slot5_probe.inc')
pack=Path('slot5/hermit.pack').read_bytes()
magic,num,size,version=struct.unpack_from('<4sIII',pack)
assert magic==b'HMT1' and version==1 and size==len(pack)
off=16+16*num+24
for i in range(num):
    start,length,w,h,W,H=struct.unpack_from('<IIHHHH',pack,16+i*16)
    assert start==off and 0<w<=W and 0<h<=H and not (W&(W-1) or H&(H-1)),i
    raw=zlib.decompress(pack[start:start+length])
    assert len(raw)==W*H*4 and any(raw),i
    off+=length
for i in range(2):
    start,length,n=struct.unpack_from('<III',pack,16+16*num+12*i)
    assert start==off and len(zlib.decompress(pack[start:start+length]))==n
    off+=length
clips=[int(x) for x in re.findall(r'\d+',Path('build/hermit_sfx.h').read_text().split('{')[1])]
assert len(clips)==6 and clips[0]==off and clips[-1]==size
for a,b in zip(clips,clips[1:]):
    n,=struct.unpack_from('<I',pack,a)
    assert n+4==b-a and n%2==0 and any(pack[a+4:b])
anim=json.loads(z.read(prefix+'images/char/hermit/Hermit.json'))['animations']
assert set(anim)=={'Idle','Hit','HitRugged'}
files={n:Path(n).name for n in names}
def dim(n):
    with Image.open(io.BytesIO(z.read(prefix+n))) as im:
        im.verify()
        return im.size
dims={n:dim(n) for n in names if n.endswith('.png')}
def png(key):
    return {Path(s).name for s in read(key)[1]['<clinit>'] if isinstance(s,str) and s.endswith('.png')}
cards={}
for k in meta('Card'):
    art,=png('cards/'+k[7:])
    lo='images/cards/'+art
    hi=lo[:-4]+'_p.png'
    w,h=dims[lo]
    W,H=dims[hi]
    chosen=hi if W>w and abs(W/H-w/h)<.02 else lo
    for f in (lo,hi):cards[f]=(f==chosen,k[7:])
assert len(cards)==154
powers={}
for k in meta('Power'):
    key=k[7:]
    if key=='PetGhostPower':
        assert 'end_turn_death' in read('powers/'+key)[1]['<init>']
        continue
    paths=png('powers/'+key)
    small,=[s for s in paths if not s.endswith('_p.png')]
    assert paths=={small,small[:-4]+'_p.png'}
    powers[small[:-4]]=key
assert len(powers)==22
assert {n[14:-4] for n in dims if n.startswith('images/powers/') and not n.endswith('_p.png')}==set(powers)|{'guns_blazing'}
for stem in powers:
    if stem!='rye_stalk':assert 'HM_POW_'+stem in runtime,stem
for k in ['BADGE','BUTTON','SELECT','FALLEN','REST_LIT','REST_DARK','ENERGY1','EMPTY1','PULSE','GHOSTFIRE','MOON','MOON_GLOW','EMBER','STREAK','END1','PRICE0','NAME0','CARD','ORB']:
    assert 'HM_'+k in runtime,k
relics={Path(n).stem for n in names if n.startswith('images/relics/') and n.count('/')==2}
outlines={Path(n).stem.removesuffix('_outline') for n in names if n.startswith('images/relics/outline/')}
assert len(relics)==14 and relics==outlines
archives={}
for n in names:
    if not n.endswith(('.rar','.zip')):continue
    tar=shutil.which('bsdtar') or shutil.which('tar') or 'bsdtar'
    data=subprocess.run([tar,'-tf','-'],input=z.read(prefix+n),stdout=subprocess.PIPE,check=True).stdout
    archives[n]=[x for x in data.decode(errors='replace').splitlines() if not x.endswith('/')]
external=[n for n in z.namelist() if 'hermit' in n.lower() and n.endswith(('.png','.ogg')) and not n.startswith((prefix,'hermit/'))]

def classify(n):
    name=files[n]
    if n in archives:return 'Архив',f'Просмотрено вложенных файлов — {len(archives[n])}'
    if n.startswith('audio/'):
        token='S_HM_'+name[7:-4].upper()
        assert token in runtime
        return 'Источник',token
    if n.startswith('localization/'):
        if n.split('/')[1] not in ('rus','eng'):return 'Другой язык','В DLC тексты на русском и английском'
        if name in ('CardStrings.json','PowerStrings.json','RelicStrings.json','PotionStrings.json'):
            return 'Источник','Подписи, названия и описания. Используются отдельные поля'
        return 'Другой текст','Отдельный файл в пакет не входит. Базовый интерфейс или текст порта'
    if n in cards:
        chosen,key=cards[n]
        return ('Источник' if chosen else 'Размер'),key
    if n.startswith('images/cards/'):
        assert name.removesuffix('_p.png').removesuffix('.png') in ('card_defend','covet')
        return 'Альтернатива','В коде карты выбрана другая версия иллюстрации'
    if n.startswith('images/betacards/'):return 'Альтернатива','Бета-иллюстрации не включены'
    if n.startswith('images/powers/'):
        stem=name.removesuffix('_p.png').removesuffix('.png')
        if not name.endswith('_p.png'):return 'Размер','Для значков взят большой исходник '+stem+'_p.png'
        if stem=='guns_blazing':return 'Резерв','Нет привязки к классу эффекта'
        if stem=='rye_stalk':return 'Резерв','RyeStalkPower не создаётся. У реликвии своя текстура'
        return 'Источник',powers[stem]+(' • подсказка' if stem in ('bounty','reprieve') else ' • статус')
    if n.startswith('images/relics/'):return 'Источник','Обводка при упаковке' if '/outline/' in n else 'Реликвия'
    if n.startswith('images/char/hermit/Spriter/'):return 'Исходник','Проект редактора. В игре используется скелет Hermit.json'
    if n.startswith('images/char/hermit/orb/'):return 'Источник','Энергия, пустая сфера или отблеск'
    if n.startswith('images/char/hermit/'):
        return 'Источник',{'corpse.png':'Поражение','shoulder.png':'У костра','shoulder2.png':'После действия'}.get(name,'Скелет, Idle / Hit / HitRugged')
    if n.startswith('images/512/'):return 'Источник','Рамка или энергия карты'
    if n.startswith('images/1024/'):return 'Размер','Для карты на 3DS используется вариант 512'
    if n.startswith('images/tip/'):return 'Другой режим','Подсказки Downfall для других встреч'
    if n.startswith('images/potion/'):return 'Источник','Слои зелья Eclipse'
    if n=='images/vfx/HermitGhostFire.png':return 'Источник','Призрачный огонь, шесть карт'
    if name in ('character7smoke.png','ending fixed.png','FromBeyondHit.png','black_moon.png'):
        assert not any(name.encode() in cl for cl in code.values()),n
        return 'Без ссылки','Не найдено прямого обращения в классах hermit'
    if n.startswith('images/ending/'):return 'Источник','Финал после победы над Сердцем'
    if n.startswith('images/charSelect/'):return 'Источник','Герой или эмблема финала'
    if n in ('images/Badge.png','images/ui/missing_texture.png'):return 'Служебный','Значок загрузчика или заглушка'
    raise ValueError(n)

rows=[]
for n in sorted(names):
    state,note=classify(n)
    rows.append((n,state,note,'×'.join(map(str,dims.get(n,())))))
stats=collections.Counter(r[1] for r in rows)
with (out/'Assets-104.csv').open('w',encoding='utf-8-sig',newline='') as f:
    writer=csv.writer(f,delimiter=';')
    writer.writerow(['Файл в hermitResources','Роль','Назначение','Размер PNG'])
    writer.writerows(rows)
with (out/'Other-104.csv').open('w',encoding='utf-8-sig',newline='') as f:
    writer=csv.writer(f,delimiter=';')
    writer.writerow(['Группа','Файл'])
    for path,nested in archives.items():
        for file in nested:writer.writerow([path,file])
    for n in external:writer.writerow(['Другие режимы и персонажи Downfall',n])
print(num,'textures, 2 rig blocks, 5 sounds. Files',len(rows),stats)
print('Archive members', {n:len(items) for n,items in archives.items()},'other modes',len(external))

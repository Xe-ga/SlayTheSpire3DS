import sys,subprocess,struct
from pathlib import Path
sys.path.insert(0,'.testlibs')
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_R0,UC_ARM_REG_PC

tool='arm-none-eabi-'
elf='build/test.elf'
subprocess.run([tool+'gcc','-O2','-marm','-march=armv6k','-mfloat-abi=soft','-nostartfiles','--specs=nosys.specs',
    '-Wl,-Ttext=0x10000,-e,test','test.c','source/store.c','source/battle.c','source/data.c','source/cards.c','source/monsters.c','-o',elf],check=True)
subprocess.run([tool+'objcopy','-O','binary',elf,'build/test.bin'],check=True)
addr=struct.unpack_from('<I',Path(elf).read_bytes(),24)[0]
cpu=Uc(UC_ARCH_ARM,UC_MODE_ARM)
cpu.mem_map(0x10000,0x400000)
cpu.mem_write(0x10000,Path('build/test.bin').read_bytes())
cpu.reg_write(UC_ARM_REG_SP,0x400000)
cpu.reg_write(UC_ARM_REG_LR,0x3f0000)
cpu.emu_start(addr,0x3f0000,count=2500000000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x3f0000
assert cpu.reg_read(UC_ARM_REG_R0)==0,('test.c, content27_checks.inc (+27000), save_test.h (+26000), watcher_checks.inc (+15000), defect_checks.inc (+12000), silent_checks.inc (+9000), act_checks.inc or card_checks.inc line',cpu.reg_read(UC_ARM_REG_R0))
print('ARM: 208 floor checkpoints, migration, deck 460 -> 45 -> 460, 20 turns of Chaos, extended journal recovery, Bell / Periapt / Omamori / Candle, Prismatic Shard on four heroes OK')
print('ARM: 300 shops, 42 potions, Watcher 75 x2 + generated cards, six progress states for all four heroes, random generators and fire triggers, Defect 75 x2, 120 Defect shops, orbs and class relics, Silent 76 x2, 120 Silent stores, 35 neutral cards x2, 75 base + 75 upgraded effects, combinations, recording regression, save round-trips, rewards, relics, 300 battles, 500 Act I plans, 200 City plans, 200 Act III plans, all four acts, keys, revivals, 12-card gate and Heart cap OK')
app=Path(sys.argv[sys.argv.index('--app')+1] if '--app' in sys.argv else 'StS3D-Polish0922.3dsx' if ('--polish0922' in sys.argv) else 'SlayTheSpire3DS.3dsx').read_bytes()
if ('--polish0922' in sys.argv):
    assert Path('romfs/rig.bin').read_bytes() in app
    assert b'sdmc:/3ds/StS3D-Polish0922/run.dat' in app and b'sdmc:/3ds/StS3D-Polish0922/options.bin' in app
    assert b'sdmc:/3ds/SlayTheSpire3DS/' not in app
    assert b'sdmc:/3ds/StS3D-Depth30/' not in app and b'depth30.done' not in app
    assert b'3DS   1.0.4' in app and b'Anthony Giovannetti' in app and b'Casey Yano' in app
    print('Polish 1.0.4 credits and shared 0.9.22 save paths OK')
art=Path('romfs/art.bin').read_bytes()
assert app.startswith(b'3DSX') and art in app[struct.unpack_from('<I',app,40)[0]:]
from artpack import textures,HEADER
count=int(Path('source/art_ids.h').read_text().split('ART_COUNT=')[1].split()[0])
assert sum(1 for _ in textures(art))==count
print('3DSX:',count,'textures OK, title textures + directory:',HEADER.unpack_from(art)[3], 'bytes')

sfx=Path('romfs/sfx.bin').read_bytes()
assert sfx in app
offsets=list(map(int,Path("source/sfx_index.h").read_text().split("clipOffsets[]={")[1].split("}")[0].split(",")))
assert len(offsets)==72 and struct.pack('<72I',*offsets) in app
p=0
for i in range(len(offsets)-1):
    assert offsets[i]==p
    n=struct.unpack_from('<I',sfx,p)[0]
    assert 0<n<=65536 and not n%2
    p+=4+n
assert p==offsets[-1]==len(sfx)
print('3DSX: 71 PCM clips OK')
packs=list(Path('romfs/lang').glob('*.bin'))
from event_languages import keys
assert len(packs)==25
for f in packs:
    data=f.read_bytes()
    assert data[:4]==b'EV01' and data in app
    for off in struct.unpack_from('<%dI'%(len(keys)*11),data,4):
        assert 4+44*len(keys)<=off<len(data)
        data[off:data.index(0,off)].decode()
print('25 event languages OK')
from ui_strings import languages,hashed,english,strings,cards
glyphset=set(map(int,Path('source/glyphs.h').read_text().split('}')[0].split('{')[1].split(',')))
# New patch text must use only glyphs present in the base installation.
import re
patch=Path('source/community_text.h').read_text(encoding='utf-8')
rows=re.findall(r'^    \{(.*)\},$',patch,re.M)
assert len(rows)==len(languages)
for row in rows:
    fields=re.findall(r'"([^"]+)"',row)
    assert len(fields)==9 and all(set(map(ord,s))<=glyphset for s in fields)
for code in languages[1:]:
    data=Path('romfs/lang/'+code+'.ui').read_bytes()
    assert data[:4]==b'UI01' and data in app
    total=struct.unpack_from('<I',data,4)[0]
    items=dict(struct.iter_unpack('<II',data[8:8+total*8]))
    assert len(items)==total and sorted(items)==list(items)
    assert all(hashed(s) in items for f,s in strings()),code
    from dimensional_strings import labels
    from heart_strings import labels as heart_labels
    event=heart_labels(code)
    assert len(event)==15 and event['!spire6'].count('{score}')==1
    for key,translation in (labels(code)|event).items():
        start=items[hashed(key)]
        assert data[start:data.index(0,start)].decode()==translation,(code,key)
    assert all(hashed('@'+str(i)) in items for i in range(len(cards)))
    for offset in items.values():
        assert 8+8*total<=offset<len(data)
        value=data[offset:data.index(0,offset)].decode()
        assert set(map(ord,value))<=glyphset,(code,value)
from ui_strings import relics,mapping
en=mapping('eng')
labels={en[n]:en[d] for n,d in relics}
assert '5 cards' in labels['Eternal Feather'] and 'heal 3 HP' in labels['Eternal Feather']
assert 'Every 3 turns' in labels['Happy Flower']
assert '50 Gold' in labels['Tiny House'] and 'HP by 5' in labels['Tiny House']
assert '5 or less' in labels['Torii'] and 'to 1' in labels['Torii']
print('25 game languages, complete UI source keys, glyphs, relic values and card tables OK')
# Simulate the sequential title load and check every declared clip boundary.
import re
from artpack import ENTRY
names={key:int(value) for key,value in re.findall(r'(\w+)=(\d+)',Path("source/art_ids.h").read_text())}
# Room overlays and baked script pages rely on compact, contiguous ranges.
from event_languages import pageFonts,legacy_events
for name,length,step in [('ALT_ROOM',len(keys)-legacy_events,1),('ALT_ITEM',13,1),('UNLOCK_ITEM',3,1),('LEGEND_PAPER',3,1),
                         ('ROOM_BASE',4,3),('ROOM_PLUS',4,3),('ROOM_BLANK',4,3)]:
    for idx in range(length):assert names[name+str(idx)]==names[name+'0']+step*idx
pages=re.findall(r'\{(\d+),(\d+)\}',Path('source/story_pages.h').read_text())
assert len(pages)==len(pageFonts)*len(keys)*11
for i,(start,num) in enumerate(pages):
    lang=list(pageFonts)[i//(len(keys)*11)]
    index=i%(len(keys)*11)
    for j in range(int(num)):
        assert int(start)+j in (names.get(f'TXT_{lang}_{index}_{j}'),names.get(f'JOIN_TXT_{lang}_{index}_{j}'))
print('19 new rooms, event faces, relics and all baked story page indices OK')
def record(i):
    return ENTRY.unpack_from(art,HEADER.size+i*ENTRY.size)
boot=HEADER.unpack_from(art)[3]
ready={i for i in range(count) if record(i)[0]<boot}
assert 32 in ready
assert all(names[k] in ready for k in ('FONT','SLATE','GLOW','PAD_A','ENABLED0','ENABLED1','ENABLED2','DISABLED0','DISABLED1','DISABLED2'))
assert boot<1024*1024
next_id=names['POSE0_0_0']
rows=Path('source/poses.h').read_text().splitlines()[3:-1]
assert len(rows)==45
for actor,row in enumerate(rows):
    clips=re.findall(r'\{([0-9.,-]+)\}',row)
    assert len(clips)==5 and clips[0]!='0'
    for key,clip in enumerate(clips):
        if clip=='0':continue
        start,n,ticks,dx,dy,w,h=map(float,clip.split(','))
        assert start==next_id and ticks>=1 and min(n,w,h)>0
        for j in range(int(n)):
            assert names[f'POSE{actor}_{key}_{j}']==next_id
            assert max(record(next_id)[2:4])==126
            next_id+=1
assert next_id==names['DIALOG_FONT']
from power_assets import icons,atlas
source_icons=atlas(Path('powers'),'powers')
icon_ids=set()
for key,im in icons():
    icon_ids.add(names[key])
    source=source_icons['48/'+key[4:]]
    l,t,r,b=source.getbbox()
    a,c,d,e=im.getbbox()
    scale=28/max(r-l,b-t)
    assert abs(d-a-(r-l)*scale)<=1 and abs(e-c-(b-t)*scale)<=1,key
print('140 status icons, source proportions within one pixel OK')
assert len(icon_ids)==140 and icon_ids.issuperset(range(names['FRONT_BEYOND']+1,names['ALT_ROOM0']))
assert max(icon_ids)==names['ALT_ROOM0']-1
for idx in icon_ids:
    assert record(idx)[2]==record(idx)[3]
for scene in ['BOTTOM','CITY','BEYOND']:
    _,size,w,h,W,H=record(names['FRONT_'+scene])
    assert not size>>31 and w==400 and 0<h<=128 and W==512 and H<=128
print('Title region OK, all',next_id-names['POSE0_0_0'],'pose indices and durations OK')
# Re-evaluate foot contact from the GPU-native alpha nibbles. A sprite drawn
# at baseline + sole[i] must end within one texel of the floor.
offsets=list(map(int,re.findall(r'\d+',Path('source/contacts.h').read_text().split('{',1)[1])))
assert len(offsets)==next_id-names['POSE0_0_0']
for idx,(w,h,W,H,raw,compact) in enumerate(textures(art)):
    if not names['POSE0_0_0']<=idx<next_id:continue
    assert compact
    # RGBA4 stores alpha in the low nibble.
    def visible(y):
        row=(y//8)*(W//8)*64+((y&1)<<1)+((y&2)<<2)+((y&4)<<3)
        for x in range(w):
            tile=(x//8)*64+(x&1)+((x&2)<<1)+((x&4)<<2)
            if raw[(row+tile)*2]&15>=7:return True
        return False
    offset=offsets[idx-names['POSE0_0_0']]
    assert 0<=offset<h and visible(h-offset-1) and not any(visible(y) for y in range(h-offset,h)),idx
print("GPU alpha contact rows verified")


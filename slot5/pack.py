"""Compile the supplied local Downfall distribution. No JVM, network or Steam writes."""
from pathlib import Path
import sys,struct,io,zlib,copy
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from java_meta import z,meta,read
from artpack import gpu_texture, ENTRY, HEADER
from PIL import Image
import json,subprocess,re,math
from PIL import ImageOps,ImageDraw,ImageFont
import spine_source as sp
from rig_format import compile_actor
from card_art import card_art,label_layer,font
original=sp.jar
sp.jar=z
def write(path,s):
    p=Path(path);data=s.encode('utf8')
    if not p.exists() or p.read_bytes()!=data:p.write_bytes(data)
def quote(s):return json.dumps(s,ensure_ascii=False)
def clean(s):
    return ' '.join(s.replace('бою..','бою.').replace('hermit:','').replace('expansioncontent:','').replace('bronze:','').replace(' NL ',' ').replace('_',' ').replace('*','').replace('[E]','\ue000').replace('　','').strip().split())
def field(ops,name,default=0):
    if '='+name not in ops:return default
    pos=ops.index('='+name)
    return next(x for x in reversed(ops[:pos]) if isinstance(x,int))
def inc(ops,name,default=0):
    return ops[ops.index(name)-1] if name in ops else default
base='hermitResources/images/'
src=meta('Card')
cards=[k[7:] for k in src]
assert len(cards)==77 and len(set(cards))==77
data=[];art=[];centers=[];retains=[]
for key in cards:
    _,m=read('cards/'+key)
    a=m['<init>'];cl=m['<clinit>'];up=m.get('upgrade',[])
    art.append('cards/'+next(x for x in cl if str(x).endswith('.png')))
    if 'DEADON' in a:centers.append(key)
    if '=selfRetain' in a or '=selfRetain' in up:retains.append((key,'=selfRetain' in up))
    typ=inc(cl,'=TYPE');rar=inc(cl,'=RARITY');tar=inc(cl,'=TARGET')
    cost=a[a.index('IMG')+1]
    vals=[field(a,n) for n in ('baseDamage','baseBlock','baseMagicNumber','defaultBaseSecondMagicNumber')]
    for plus in range(2):
        if plus:
            vals=[v+inc(up,'upgrade'+k) for v,k in zip(vals,['Damage','Block','MagicNumber','DefaultSecondMagicNumber'])]
            cost=inc(up,'upgradeBaseCost',cost)
        flags=[tar=='ENEMY',tar in ('ALL_ENEMY','ALL'),field(up if plus and '=exhaust' in up else a,'exhaust'),field(up if plus and '=isEthereal' in up else a,'isEthereal'),field(up if plus and '=isInnate' in up else a,'isInnate'),'STRIKE' in a]
        row=[str(cost),'T_'+('STATUS' if typ=='CURSE' else typ),'R_'+{'BASIC':'STARTER','CURSE':'SPECIAL'}.get(rar,rar),*map(lambda x:str(int(x)),flags),*map(str,vals[:3])]
        data.append((key,plus,','.join(row),vals[3]))
header='#pragma once\nenum { S5_FIRST=CARD_TOTAL,\n    H_'+',\n    H_'.join([cards[0]+'=S5_FIRST']+cards[1:])+',\n    S5_END, S5_N=S5_END-S5_FIRST,SLOT5_ID=0x484d01u\n};\n_Static_assert(S5_N==77 && S5_END<=512,"Hermit card ID range");\n'
header+='#define HERMIT_DEAD_ON(k) ('+' || '.join('(k)==H_'+k for k in centers)+')\n'
header+='#define HERMIT_RETAIN(k,u) ('+' || '.join('((k)==H_'+k+(' && (u)' if u else '')+')' for k,u in retains)+')\n'
write('source/hermit_ids.h',header)
defs='// Derived locally from the user-selected mod. Card IDs follow its English catalog.\nstatic const CardDef defs5[2][2][S5_N]={\n'
for lang in ['rus','eng']:
    entries=meta('Card',lang);defs+='{\n'
    for level in range(2):
        defs+='{\n'
        for key,plus,row,second in data:
            if plus!=level:continue
            e=entries['hermit:'+key]
            name=clean(e['NAME'])+('+' if plus and key not in ['MementoCard','ImpendingDoom'] else '')
            desc=clean((e.get('UPGRADE_DESCRIPTION') if plus and key not in ['BlackWind','FinalCanter'] else None) or e['DESCRIPTION']).replace('!SecondMagic!',str(second))
            if key=='Snapshot' and lang=='rus':desc='Наносит !D! урона.\nВ яблочко: даёт Защиту, равную потере ОЗ врага.'
            assert '%' not in desc and '!Second' not in desc
            defs+='    {'+quote(name)+','+quote(desc)+','+row+'},\n'
        defs+='},\n'
    defs+='},\n'
defs+='};\n'
write('build/hermit_defs.h',defs)
print('Dead On',centers,'Retain',retains)
for key,plus,row,second in data:
    if not plus:print(key,row,second)

def sample(i,j,clips):
    # The three tracks in this version contain only bone timelines.
    result={}
    for c,clip in clips.items():
        anim=j['animations'][clip]
        assert set(anim)=={'bones'}
        duration=max(t[-1]['time'] for v in anim['bones'].values() for t in v.values())
        n=round(duration*24)
        seq=[]
        for f in range(n+1):
            t=f*duration/n
            world={}
            pose=copy.deepcopy(j['bones'])
            byname={b['name']:b for b in pose}
            for b in pose:
                for typ,track in anim['bones'].get(b['name'],{}).items():
                    assert typ in ('rotate','translate','scale','shear')
                    if typ=='rotate':b['rotation']=b.get('rotation',0)+sp.tween(track,t,'angle')
                    for k in 'xy':
                        if typ=='shear':b['shear'+k]=sp.tween(track,t,k)
                        if typ=='translate':b[k]=b.get(k,0)+sp.tween(track,t,k)
                        if typ=='scale':
                            axis='scale'+k.upper()
                            b[axis]=b.get(axis,1)*sp.tween(track,t,k,1)
                local=sp.transform(b)
                for col,axis in enumerate('xy'):
                    angle=sp.math.radians(b.get('shear'+axis,0))
                    cos,sin=sp.math.cos(angle),sp.math.sin(angle)
                    local[:2,col]=sp.np.array([[cos,-sin],[sin,cos]])@local[:2,col]
                world[b['name']]=world.get(b.get('parent'),sp.np.eye(3))@local
            # Both feet have two-bone constraints. Solve in the waist's local
            # space, preserving the bend sign and the knee attachment offset.
            for link in j['ik']:
                first,second=link['bones']
                thigh,shin=byname[first],byname[second]
                hip=world[thigh['parent']]
                goal=sp.np.linalg.solve(hip,world[link['target']][:,2])
                dx,dy=goal[:2]-[thigh['x'],thigh['y']]
                a,b=math.hypot(shin['x'],shin['y']),shin['length']
                offset=math.atan2(shin['y'],shin['x'])
                bend=math.acos(max(-1,min(1,(dx*dx+dy*dy-a*a-b*b)/(2*a*b))))
                if not link['bendPositive']:bend=-bend
                heading=math.atan2(dy,dx)-math.atan2(b*math.sin(bend),a+b*math.cos(bend))
                thigh['rotation']=math.degrees(heading-offset)
                shin['rotation']=math.degrees(bend+offset)
                world[first]=hip@sp.transform(thigh)
                world[second]=world[first]@sp.transform(shin)
                toe=world[second]@sp.np.array([b,0,1])
                distance=math.hypot(dx,dy)
                if abs(a-b)<=distance<=a+b:
                    assert sp.np.linalg.norm(toe[:2]-world[link['target']][:2,2])<.001
            order=[((k,v['attachment']),0xffffffff,[]) for k,v in enumerate(j['slots']) if v.get('attachment')!='shadow']
            seq.append((sp.np.array(list(world.values()))[:,:2,:],order))
        result[c]=seq
    return result
folder=Path(base+'char/hermit')
j=json.loads(sp.read(folder/'Hermit.json'))
rig=compile_actor(70,folder,'Hermit',j,{0:'Idle',1:'Hit',2:'HitRugged'},sample)
extra={'BUTTON':('charSelect/HermitButton.png',88),'SELECT':('charSelect/hermitSelect.png',400),'LOCKET':('relics/memento.png',64),'FALLEN':('char/hermit/corpse.png',156),'ORB':('512/card_small_orb.png',48)}
for i in range(1,7):extra['ENERGY'+str(i)]=(f'char/hermit/orb/layer{i}.png',96)


relics=['Momento','RyeStalk','BartenderGlass','Horseshoe','Spyglass','RedScarf','DentedPlate','PetGhost','CharredGlove','ClaspedLocket','StraightRazor','BrassTacks','BlackPowder','BloodyTooth']
files='memento rye_stalk bartenders_glass horseshoe spyglass red_scarf dented_plate pet_ghost charred_glove clasped_locket straight_razor brass_tacks black_powder bloody_tooth'.split()
extra.pop('LOCKET')
for name,file in zip(relics,files):extra['ITEM_'+name]=('relics/'+file+'.png',64)
def layer(im,color):
    out=Image.new('RGBA',im.size,color)
    out.putalpha(im.getchannel('A'))
    return out
def bottle(shape,color):
    is_void=shape=='eclipse'
    def load(part):
        if is_void:return sp.pic(base+'potion/potion_eclipse_'+part+'.png')
        return Image.open(io.BytesIO(original.read('images/potion/'+shape+'/'+part+'.png'))).convert('RGBA')
    im=layer(load('outline'),'#16181e')
    im.alpha_composite(layer(load('liquid'),color))
    # Eclipse has a separate liquid overlay in addition to its spots.
    if is_void:
        im.alpha_composite(layer(load('hybrid'),'#7e508d'))
        im.alpha_composite(load('spots'))
    im.alpha_composite(load('glass' if is_void else 'body'))
    return im.crop(im.getbbox())
custom={'tonic':bottle('fairy','#ffa12b'),'bile':bottle('spiky','#6a2547'),'eclipse':bottle('eclipse','#4f3574')}
for name in custom:extra[name.upper()]=(name,48)
for i in range(1,6):extra['EMPTY'+str(i)]=(f'char/hermit/orb/layer{i}d.png',96)
extra['PULSE']=('char/hermit/orb/vfx.png',128)
extra['GHOSTFIRE']=('vfx/HermitGhostFire.png',96)
extra['BADGE']=('charSelect/leaderboard.png',64)
for key,name in [('REST_LIT','shoulder'),('REST_DARK','shoulder2')]:
    tex=sp.pic(base+'char/hermit/'+name+'.png')
    custom[key]=ImageOps.fit(tex,(400,240),Image.Resampling.LANCZOS).crop((0,76,180,240))
    extra[key]=(key,180)
# All three panels share a 16:10 artboard. Keep their original offsets.
for i in range(1,4):extra['END'+str(i)]=(f'ending/ending_{i}.png',384)
for key,stem,size in [('MOON','red_moon',192),('MOON_GLOW','moon_glow',256),
                      ('EMBER','orb',32),('EMBER_GLOW','orb_glow',32),
                      ('STREAK','orb_long',96),('STREAK_GLOW','orb_glow_long',96)]:
    extra[key]=('ending/'+stem+'.png',size)
# Do not crop a relic and its outline independently. The outline has its own
# margin and the dark contour must remain on the original pixel grid.
for key,stem in zip(relics,files):
    name='relics/'+stem+'.png'
    path='relics/outline/'+stem
    if base+path+'.png' not in z.namelist():path+='_outline'
    outline=sp.pic(base+path+'.png')
    im=sp.pic(base+name)
    assert outline.size==im.size
    composite=layer(outline,'#171418')
    composite.alpha_composite(im)
    custom[name]=composite

def plain(s):return clean(re.sub(r'#[rgbywp]','',s).replace(' [REMOVE_SPACE]','')).replace('ВЫ ','Вы ')
itemTable='// Class-only items in the order used by the pack.\n'
for kind,keys in [('Relic',relics),('Potion',['Tonic','BlackBile','Eclipse'])]:
    itemTable+='static const char *const hermit'+kind+'Text[2]['+str(len(keys))+'][3]={\n'
    for lang in ['rus','eng']:
        itemTable+='{\n'
        for key in keys:
            entry=meta(kind,lang)['hermit:'+key]
            d=entry['DESCRIPTIONS']
            if lang=='rus' and kind=='Potion':desc=['Даёт 1 Стойкость.', 'Накладывает 6 Травмы на врага.', 'Верните в руку карту из сожжённых. В этом ходу она стоит 0.'][keys.index(key)]
            elif lang=='rus':desc=d[0]
            elif key=='BartenderGlass':desc='Gain a random potion each time you use one. You can use at most 2 potions per combat.'
            elif key=='ClaspedLocket':desc='Replaces Old Locket. Add 2 Injuries. Each turn, Exhaust the first Curse drawn and draw 2 cards.'
            elif key=='Eclipse':desc='Return a card from your exhaust pile to your hand. It costs 0 this turn.'
            else:
                nums={'CharredGlove':[3],'RedScarf':[3],'StraightRazor':[15],'BrassTacks':[2],'BlackPowder':[2],'BloodyTooth':[7,35],'Tonic':[1],'BlackBile':[6]}.get(key,[])
                desc=d[0]+''.join(str(x)+s for x,s in zip(nums,d[1:]))
            if key=='Momento' and lang=='rus':desc='В начале боя добавляет в руку карту «Напоминание».'
            if key=='DentedPlate' and lang=='rus':desc='Если осталось не больше половины ОЗ, в начале хода получите 1 энергию и возьмите карту.'
            itemTable+='{'+','.join(quote(plain(s)) for s in [entry['NAME'],desc,entry.get('FLAVOR','')])+'},\n'
        itemTable+='},\n'
    itemTable+='};\n'
write('build/hermit_items.h',itemTable)
# The card energy orb is a subregion in a transparent 512x512 source.
orb=sp.pic(base+'512/card_default_gray_orb.png')
orb=orb.crop(orb.getbbox()).resize((84,84),Image.Resampling.LANCZOS)
for color,ink in enumerate(('#fff8d8','#a3ff57','#ff8980')):
    for n in range(12):
        text='X' if n==11 else str(n)
        key='price'+str(color*12+n)
        tile=orb.copy()
        pen=ImageDraw.Draw(tile)
        face=font(60 if n!=10 else 48)
        box=pen.textbbox((0,0),text,font=face)
        pen.text((42-(box[0]+box[2])/2,42-(box[1]+box[3])/2),text,font=face,fill=ink,stroke_width=5,stroke_fill='#260f0b')
        custom[key]=tile;extra[key.upper()]=(key,40)
# The mod chooses its textures in the power classes, not by card name.
# Fail the build if a new power, unpaired texture or unknown file appears.
power_root=base+'powers/'
power_png={Path(p).name for p in z.namelist() if p.startswith(power_root) and p.endswith('.png')}
small={p for p in power_png if not p.endswith('_p.png')}
assert power_png == small | {p[:-4]+'_p.png' for p in small}
powers={}
for ident in meta('Power'):
    key=ident.split(':')[1]
    cl=read('powers/'+key)[1]
    if key=='PetGhostPower':
        assert 'end_turn_death' in cl['<init>'] # original atlas, no separate mod art
        continue
    paths={Path(a).name for a in cl['<clinit>'] if isinstance(a,str) and a.endswith('.png')}
    name,=small & paths
    assert paths=={name,name[:-4]+'_p.png'} and name not in powers
    powers[name]=key
assert small-set(powers)=={'guns_blazing.png'}, small-set(powers)
def power_icon(name,im):
    cropped=im.crop(im.getbbox())
    assert cropped.getbbox(), name
    custom[name]=ImageOps.pad(cropped,(32,32),Image.Resampling.LANCZOS,color=(0,0,0,0))
    extra[name]=(name,32)
names=[]
for png in sorted(small):
    stem=png[:-4]
    power_icon('POW_'+stem,sp.pic(power_root+stem+'_p.png'))
    key=powers.get(png)
    if key:
        labels=[plain(meta('Power',lang)['hermit:'+key]['NAME']) for lang in ('rus','eng')]
        names.append('    case HM_POW_'+stem+': return uiLang?'+quote(labels[1])+':'+quote(labels[0])+';')
    print('Power',key or 'unused asset',stem)
power_icon('POW_stun',Image.open(io.BytesIO(original.read('images/ui/intent/stun.png'))).convert('RGBA'))
write('build/hermit_powers.h','// Names read from the installed mod.\n'+'\n'.join(names)+'\n')
resources=[(p,128) for p in art]+list(extra.values())
for lang in ['rus','eng']:
    entries=meta('Card',lang)
    for plus in range(2):
        for index,key in enumerate(cards):
            text=clean(entries['hermit:'+key]['NAME'])
            tier=data[2*index][2].split(',')[2][2:].lower()
            if tier not in ('rare','uncommon'):tier='common'
            tag='label_'+lang+str(plus)+key
            custom[tag]=label_layer(Image.new('RGBA',(338,224)),text,tier,plus).copy()
            resources.append((tag,128))
out=io.BytesIO()
out.write(bytes(16+16*len(resources)+24));entries=[]
for p,size in resources:
    im=custom[p] if p in custom else sp.pic(base+p)
    if p.startswith("relics/") or p in ("charSelect/HermitButton.png","charSelect/leaderboard.png"):im=im.crop(im.getbbox())
    if p=="charSelect/hermitSelect.png":im=ImageOps.fit(im,(400,240),Image.Resampling.LANCZOS)
    if p in art:
        _,_,row,_=data[2*art.index(p)]
        _,t,r,*_=row.split(',')
        typ=t[2:] if t!='T_STATUS' else 'SKILL'
        # Downsample the full-size illustration before applying the card mask.
        hd=p[:-4]+'_p.png'
        if base+hd in z.namelist():
            full=sp.pic(base+hd)
            if full.width>im.width and abs(full.width/full.height-im.width/im.height)<.02:im=full
        bg=sp.pic(base+'512/bg_'+typ.lower()+'_default_gray.png')
        im=card_art(dict(asset='hermit',type=typ,rarity=r[2:]),blank=True,custom=(bg,im))
    w,h=im.size
    w,h=round(size*w/max(w,h)),round(size*h/max(w,h))
    _,(_,_,W,H,raw)=gpu_texture(im,w,h)
    buf=zlib.compress(raw,6)
    entries.append(ENTRY.pack(out.tell(),len(buf),w,h,W,H))
    out.write(buf)
rig_entries=[]
for raw in rig:
    buf=zlib.compress(raw,6)
    assert len(buf)<=524288
    rig_entries.append(struct.pack('<III',out.tell(),len(buf),len(raw)))
    out.write(buf)
sound_offsets=[]
for name in ['gun','gun2','gun3','reload','spin']:
    sound_offsets.append(out.tell())
    pcm=subprocess.run(['ffmpeg','-loglevel','error','-i','pipe:0','-ar','22050','-ac','1','-t','1.35','-f','s16le','pipe:1'],
        input=z.read('hermitResources/audio/hermit_'+name+'.ogg'),stdout=subprocess.PIPE,check=True).stdout
    assert 0<len(pcm)<=60000
    out.write(struct.pack('<I',len(pcm)));out.write(pcm)
sound_offsets.append(out.tell())
write('build/hermit_sfx.h','static const u32 hmClipOffsets[]={'+','.join(map(str,sound_offsets))+'};\n')
out.seek(0)
out.write(HEADER.pack(b'HMT1',len(entries),len(out.getvalue()),1))
out.write(b''.join(entries+rig_entries))
blob=out.getvalue()
Path('slot5/hermit.pack').write_bytes(blob)
write('source/hermit_manifest.h','#pragma once\n#define HM_BYTES '+str(len(blob))+'u\n#define HM_CRC '+hex(zlib.crc32(blob))+'u\n#define HM_N '+str(len(entries))+'\n')
write('source/hermit_art.h','#pragma once\nenum { HM_CARD=ART_COUNT, HM_BUTTON=ART_COUNT+'+str(len(cards))+', HM_'+', HM_'.join(list(extra)[1:])+', HM_NAME0, HM_END=HM_NAME0+308 };\n')
print('OK',len(blob),len(entries))

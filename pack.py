"""Compile the user's desktop resources for PICA200. Run from the project root."""
import io, json, math, struct, zipfile, sys
builder='--builder' in sys.argv
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageOps

from spine_source import root, jar, read, pic, atlas, spine, transform, tween, lru_cache

Path('build').mkdir(exist_ok=True)
Path('romfs').mkdir(exist_ok=True)
import motion,artpack
poses=motion.bake(read,spine)

packed=[]
def emit(im,w,h):
    im,texture=artpack.gpu_texture(im,w,h)
    packed.append(texture)
    if builder and len(packed) in (100,380,800,1250,1700,2350,3100,4100,5100,6100,7100):
        print('@%d|art'%(60+(100,380,800,1250,1700,2350,3100,4100,5100,6100,7100).index(len(packed))),flush=True)
    return im

from catalog import generate
rows,files=generate()
rows=rows[:267]+rows[270:280]  # New event faces are packed in a separate strip.
for path,content in files.items(): Path(path).write_text(content,encoding='utf8')
names=[r['asset'] for r,_ in rows]
for name in names[:24]:
    emit(pic(next((root/'images/1024Portraits/red').glob('*/'+name+'.png')).relative_to(root)),96,68)
preview=Image.new('RGBA',(800,480),'#333344')
for i,name in enumerate(['slimeS','louseRed','cultist','nobGremlin','boss/guardian','jawWorm','hero']):
    im=Image.open(f'build/poses8/{24 if i==6 else i}_0_0.png')
    emit(im,*im.size)
    preview.alpha_composite(im,(114*i,150-im.height))
scene=atlas(Path('bottomScene'),'scene')
bg=scene['bg'].copy()
for key in ['mod/midWall','mod/mg','mod/ceiling','mod/fg']:
    part=scene[key]
    bg.alpha_composite(part,(0,bg.height-part.height))
from PIL import ImageFilter
bg=ImageOps.fit(bg,(400,240),Image.Resampling.LANCZOS).filter(ImageFilter.UnsharpMask(radius=1.1,percent=58,threshold=3))
preview.alpha_composite(emit(bg,400,240),(0,220))
from title_layers import title_views
title,title_bottom,logo,titleCloud=title_views()
preview.alpha_composite(emit(title,400,240),(400,220))
for n in 'monster elite rest chest boss/guardian shop event'.split():
    im=pic('images/ui/map/'+n+'.png')
    im=im.crop(im.getbbox())
    ink=Image.new('RGBA',im.size,'white');ink.putalpha(im.getchannel('A'))
    emit(ink,128,128) if n=="boss/guardian" else emit(ink,48,48)
for n in 'burningBlood vajra bag_of_prep anchor hourglass gremlin_horn lantern'.split():
    emit(pic('images/relics/'+n+'.png'),32,32)
pic('images/ui/charSelect/ironcladButton.png').resize((48,48)).save('icon.png')
preview.save('preview.png')
from PIL import ImageFont,ImageFilter,ImageEnhance
def ui(n):
    im=pic('images/ui/'+n+'.png')
    return im.crop(im.getbbox())
def font(sz):return ImageFont.truetype(str(root/'font/rus/FiraSansExtraCondensed-Bold.ttf'),sz)
def flat(im,color):
    result=Image.new('RGBA',im.size,color)
    result.putalpha(im.getchannel('A'))
    return result
ids={}
def asset(name,im,w,h):
    if (w,h)==(160,160) and (name.startswith(('EVENT_', 'QUESTION','NEW_EVENT','BEYOND_EVENT','CITY_'))):
        mask=Image.new('L',(640,640))
        ImageDraw.Draw(mask).rounded_rectangle((0,0,639,639),radius=33,fill=255)
        im=im.copy()
        im.putalpha(mask.resize((160,160),Image.Resampling.LANCZOS))
    ids[name]=47+len(ids)
    emit(im,w,h)
for n,path in zip('HEART GOLD FLOOR DECK SWORD SHIELD BUFF DEBUFF WEAK DRAW DISCARD BUTTON'.split(),
    'topPanel/panelHeart topPanel/panelGoldBag topPanel/floor topPanel/deck intent/attack/attack_intent_2 intent/defend intent/buff1 intent/debuff1 intent/debuff2 deckButton/base discardButton/base topPanel/endTurnButton'.split()):
    im=ui(path)
    if n=='BUTTON':im=ImageEnhance.Color(ImageEnhance.Brightness(im).enhance(1.6)).enhance(1.8)
    asset(n,im,128 if n=='BUTTON' else 32,48 if n=='BUTTON' else 32)
rng=np.random.default_rng(21)
def noise(w,h):
    return np.asarray(Image.fromarray(rng.integers(0,255,(h,w),dtype=np.uint8)).resize((512,256),Image.Resampling.BICUBIC),float)/255-.5
grain=noise(12,7)*16+noise(46,24)*10+noise(512,256)*8
def material(name,base,amp):
    a=np.clip(np.array(base)[None,None,:]+grain[:,:,None]*amp,0,255).astype(np.uint8)
    im=Image.fromarray(a).convert('RGBA')
    if name=='PAPER':
        paper=ui('map/mapMid').resize(im.size)
        im=Image.blend(im,paper,.23)
        im.putalpha(255)
        # Wrap the paper vertically, blending the seam inside the tile.
        a=np.array(im,dtype=float)
        for y in range(22):
            blend=.5*(1-y/22)
            a[y],a[-y-1]=a[y]*(1-blend)+a[-y-1]*blend,a[-y-1]*(1-blend)+a[y]*blend
        im=Image.fromarray(a.astype('uint8'))
    asset(name,im,512,256)
material('PAPER',[224,192,142],1.7)
asset('SLATE',ImageOps.fit(Image.open('ui-backdrop.png').convert('RGBA'),(320,240),Image.Resampling.LANCZOS),320,240)
for i in range(1,6):
    im=pic('images/ui/topPanel/red/layer%d.png'%i)
    asset('ORB'+str(i),im,64,64)
for n,color in [('POT_RED','#fb523c'),('POT_BLUE','#40c2ff')]:
    im=pic('images/potion/bottle/outline.png')
    im.alpha_composite(flat(pic('images/potion/bottle/liquid.png'),color))
    im.alpha_composite(pic('images/potion/bottle/body.png'))
    im=im.crop(im.getbbox())
    asset(n,im,32,32)
def frame(name,fill,stroke,w,h):
    im=Image.new('RGBA',(w,h))
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((1,1,w-2,h-2),8,fill,stroke,3)
    d.line((10,3,w-11,3),'#f6f3cc70',1)
    asset(name,im,w,h)
panel=Image.new('RGBA',(512,256))
d=ImageDraw.Draw(panel)
for inset,col in [(1,'#080e17'),(4,'#8babb8'),(6,'#405364'),(10,'#192b37'),(12,'#11202bf8')]:
    d.rounded_rectangle((inset,inset,511-inset,255-inset),24-inset,fill=col)
d.line((34,6,478,6),'#d6be8c',2)
asset('PANEL',panel,256,128)
frame('BAR','#48171a','#1b1016',128,24)
frame('LIFE','#b92626','#691017',128,24)
im=Image.new('RGBA',(96,128))
ImageDraw.Draw(im).rounded_rectangle((10,10,85,117),7,'#ffb326')
halo=im.filter(ImageFilter.GaussianBlur(5))
ImageDraw.Draw(halo).rounded_rectangle((10,10,85,117),7,'#ffde63','#fff0ac',2)
asset('HALO',halo,96,128)
im=Image.new('RGBA',(128,128))
d=ImageDraw.Draw(im)
for r in range(64,0,-1):d.ellipse((64-r,64-r,64+r-1,64+r-1),(255,255,255,int(255*(1-r/64)**2)))
asset('GLOW',im,128,128)
for n in ['map/circle1','map/dot1','combat/reticleCorner']:
    im=ui(n) if 'reticle' in n else flat(ui(n),'white')
    asset(n.split('/')[-1].upper(),im,48,48)
from event_languages import build as compile_languages
glyph=Image.new('RGBA',(512,1024))
dialogFont=glyph.copy()
d=ImageDraw.Draw(glyph)
letters=[*range(32,127),*range(1040,1104),1025,1105,8212,8226,8593,8595,215,8592,8594]
letters.extend(x for x in compile_languages() if x not in letters)
if builder:
    # The shipped binary indexes the original base sheet, even after a translation edit.
    letters=json.loads(Path('base_chars.json').read_text())
assert len(letters)<=16*28
# Keep the face inside its logical advance. The old 2px stroke could
# overpaint the preceding letter (notably б, д, у, Ж) after pixel snapping.
f=font(25)
width=[]
for i,v in enumerate(letters):
    ch=chr(v)
    advance=round(f.getlength(ch))+1
    mask=Image.new('L',(48,36))
    ImageDraw.Draw(mask).text((8,26),ch,font=f,anchor='ls',fill=255)
    bounds=mask.getbbox()
    if bounds:
        left,top,right,bottom=bounds
        ink=mask.crop(bounds)
        # At least one pixel on each side for the outline.
        advance=max(advance,ink.width)
        face=min(ink.width,advance-2)
        ink=ink.resize((face,ink.height),Image.Resampling.LANCZOS)
        tile=Image.new('L',(32,36))
        tile.paste(ink,(3+(advance-face)//2,top))
        dialogFont.paste('white',(i%16*32,i//16*36,i%16*32+32,i//16*36+36),tile)
        edge=tile.filter(ImageFilter.MaxFilter(3))
        cell=Image.new('RGBA',tile.size,'#100d16')
        cell.putalpha(edge)
        cell.paste('white',(0,0,32,36),tile)
        l,_,r,_=cell.getbbox()
        assert 3<=l and r<=3+advance and 3+advance<32
        glyph.paste(cell,(i%16*32,i//16*36))
    width.append(advance)
asset('FONT',glyph,512,1024)
Path('source/glyphs.h').write_text('static const unsigned short chars[]={'+','.join(map(str,letters))+'};\nstatic const unsigned char advances[]={'+','.join(map(str,width))+'};\n')
import re
# Compact cards use the original type silhouettes and rarity ribbons.
from card_art import sheet,card_layer,trim,card_art
for i,(meta,_) in enumerate(rows):asset('MINI'+str(i),card_art(meta,'blue' if 191<=i<266 else 'green' if 115<=i<190 else 'gray' if i>=80 else 'red'),96,128)
asset('COST_BADGE',trim(card_layer('card_red_orb')),32,32)
camp=scene['campfire'].copy()
camp.alpha_composite(scene['mod/campfireKindling'])
silentcamp=camp.copy()
silentcamp.alpha_composite(pic('images/characters/theSilent/shoulder.png'))
asset('SILENT_CAMP',silentcamp,400,240)
camp.alpha_composite(pic('images/characters/ironclad/shoulder.png'))
asset('CAMP',camp,400,240)
for i in range(6):
    im=pic('images/vfx/map/flame_1_%d.png'%i)
    asset('FIRE%d'%i,im.crop(im.getbbox()),32,48)
# Keep all sheets aligned to the same crop so marginalia continue across screens.
from room_assets import paper_sheets
for name,im in paper_sheets():asset(name,im,*im.size)
for i,key in enumerate(('mediumChest','mediumChestOpened')):
    im=pic('images/npcs/'+key+'.png')
    asset('CHEST%d'%i,im.crop(im.getbbox()),156,112)
for i,part in enumerate(['strength','weak','vulnerable','demonForm','ritual']):
    im=atlas(Path('powers'),'powers')['48/'+part]
    asset('STATUS%d'%i,im.crop(im.getbbox()),24,24)
im=ui('combat/block')
asset('BLOCK_ICON',im,24,24)
for i in range(1,6):
    part=pic('images/ui/map/circle%d.png'%i)
    asset('RING%d'%i,flat(part,'white'),64,64)
for name in ['bloodVial','marbles','strawberry','pear','pantograph','mango','oldCoin','ginger','horn_cleat']:
    im=pic('images/relics/'+name+'.png')
    asset('REL_'+name,im,32,32)
for name in ['smallChest','largeChest']:
    for state in ['','Opened']:
        im=pic('images/npcs/'+name+state+'.png')
        asset('BOX_'+name+state,im.crop(im.getbbox()),156,112)
mobnames='blueSlaver redSlaver sentry lagavulin fungi looter slimeM slimeL angryGremlin fatGremlin femaleGremlin thiefGremlin slimeAltS slimeAltM louseGreen slimeAltL wizardGremlin boss/slime'.split()
for i,name in enumerate(mobnames):
    im=Image.open(f'build/poses8/{i+6}_0_0.png')
    asset('MOB_'+name.split('/')[-1],im,*im.size)
for name in ['core','plasma1','plasma2','plasma3','shadow']:
    asset('GHOST_'+name,trim(pic('images/monsters/theBottom/boss/ghost/'+name+'.png')),128,128)
sleep,_=spine(Path('images/monsters/theBottom/lagavulin'),0,'Idle_1')
asset('SLEEPING',trim(sleep),112,96)
asset('EMPTY_SLOT',trim(pic('images/potion/potion_placeholder.png')),32,32)
for name in ['sleep','smith','outline']:asset('SITE_'+name,ui('campfire/'+name),128,84)
for name in ['slime','hexaghost']:asset('MAP_'+name,ui('map/boss/'+name),128,128)
asset('VFX_SLASH',trim(pic('images/vfx/combat/slash_1.png')),24,120)
asset('VFX_SHIELD',ui('combat/block'),64,64)
asset('VFX_WEB',trim(pic('images/vfx/web.png')),96,96)
asset('VFX_ORB',trim(pic('images/vfx/orb.png')),64,64)
site=ImageEnhance.Brightness(scene['campfire']).enhance(.65).resize((640,480))
cloud=Image.new('L',site.size)
pen=ImageDraw.Draw(cloud)
for x,y,rx,ry in [(320,212,270,151),(182,195,159,120),(462,195,159,120),(320,126,142,90),(300,295,148,81)]:pen.ellipse((x-rx,y-ry,x+rx,y+ry),242)
site.paste('#e9ddd0',(0,0,640,480),cloud.filter(ImageFilter.GaussianBlur(22)))
asset('SITE_BG',site,320,240)
for j,name in enumerate(['fishing','cleric','shiningLight','goopPuddle','livingWall','scrapOoze','shrine1','shrine2','shrine3']):
    asset('EVENT_'+str(j),ImageOps.fit(pic('images/events/'+name+'.jpg'),(160,160)),160,160)
neow,_=spine(Path('images/npcs/neow'))
asset('EVENT_NEOW',ImageOps.contain(trim(neow),(248,159)),248,159)
# Fixed-size corners and stretchable centre strips prevent anisotropic rims.
xs=[0,32,480,512];ys=[0,32,224,256]
for j in range(3):
    for i in range(3):
        tile=panel.crop((xs[i],ys[j],xs[i+1],ys[j+1]))
        asset('RIM%d'%(3*j+i),tile,32 if i==1 else 16,16)
for i,(_,meta) in enumerate(rows):
    asset('PLUSFACE'+str(i),card_art(meta,'blue' if 191<=i<266 else 'green' if 115<=i<190 else 'gray' if i>=80 else 'red',True),96,128)
from items import relics,potions
for i,(*_,name) in enumerate(relics[:166]):asset('ITEM'+str(i),ImageOps.pad(trim(pic('images/relics/'+name)),(64,64),method=Image.Resampling.LANCZOS,color=(0,0,0,0)),64,64)
colors='ffac12 509aff cc1832 3ed5ad ffc37a 55e467 ff7420 f63820 e52668 59caef 74bd3e c53cae fa4343 51b9ff ffc542 ebf3fa f94739 65f1a2 ff842e df64cd 85d3ec e89242 f8d146 6dbed2 bd70ff f27c42 a256cd 954ed7 f47358 9dda36 fca0ed 998cc2 50fabf 7bec43 bcecea ecffff 6cdbff 118bd7 7437a6'.split()
dims=[]
for i,(*_,shape) in enumerate(potions[:39]):
    base='images/potion/'+('potion_'+shape.lower()+'_' if len(shape)==1 else shape.lower()+'/')
    im=flat(pic(base+'outline.png'),'#19212b')
    im.alpha_composite(flat(pic(base+'liquid.png'),'#'+colors[i]))
    im.alpha_composite(pic(base+('glass' if len(shape)==1 else 'body')+'.png'))
    w,h=trim(im).size
    dims.append(f'{w}.f/{h}')
    asset('ELIXIR'+str(i),trim(im),48,48)
Path('source/bottle_aspect.h').write_text('static const float bottleAspect[]={'+','.join(dims)+'};\n')
for name in 'a b x y lb rb left right up down'.split():
    asset('PAD_'+name.upper(),ui('controller/switch/'+name),24,24)
for state in ('enabled','disabled'):
    im=ui('event/'+state+'Button')
    w,h=im.size
    for j,(a,b) in enumerate([(0,h//2),(h//2,w-h//2),(w-h//2,w)]):
        asset(state.upper()+str(j),im.crop((a,0,b,h)),16 if j!=1 else 128,32)
asset('BANNER',ui('selectBanner'),224,40)
for nm in ['recall','toke','dig','train']:asset('SITE_'+nm,ui('campfire/'+nm),128,84)
asset('KEY_LINK',ui('reward/relic_link'),24,36)
asset('BLUE_FRAGMENT',trim(pic('images/relics/sapphire_key.png')),48,48)
for nm in ['standard','daily','loop','card','relics','potion','gamesettings','input_settings','credits']:
    asset('SUB_'+nm,pic('images/ui/mainMenu/portrait/'+nm+'.jpg').convert('RGBA'),112,70)
asset('SUB_PANEL',ui('mainMenu/menuPanel'),100,178)
# Preserve fixed end caps on buttons, and edge alpha on stacked tooltip pieces.
for tag,path,w,h in [
 ('UI_BACK','topPanel/cancelButton',126,38),('UI_GO','topPanel/proceedButton',100,51),
 ('UI_FOCUS','mainMenu/menu_option_highlight',216,55),('UI_RIM','mainMenu/menuPanelFrame',96,64),
 ('UI_TUTOR','tip/ftue',300,131),('UI_SCROLL','combat/combatDeckBanner',240,41),
 ('UI_RELIC','relicPopup',164,208),('UI_REWARD','reward/rewardListItemPanel',244,48)]:
    asset(tag,ui(path),w,h)
for part in ['Top','Mid','Bot']:
    asset('UI_TIP_'+part,pic('images/ui/tip/tip'+part+'.png'),256,26)
for tier in ['Common','Uncommon','Rare','Boss']:
    asset('UI_FRAME_'+tier,ui('relicFrame'+tier),96,93)
for tag,path in [('TURN','topPanel/endTurnButton'),('ACCEPT','topPanel/confirmButton')]:
    src=ui(path)
    w,h=src.size
    for k,(l,r) in enumerate(((0,h//2),(h//2,w-h//2),(w-h//2,w))):
        asset('UI_'+tag+str(k),src.crop((l,0,r,h)),24 if k!=1 else 96,48)
asset('INK_STROKE',Image.new('RGBA',(8,8),'white'),8,8)
asset('TALK',ImageOps.mirror(ui('dialog/speechBubble2')),132,80)
merchant,_=spine(Path('images/npcs/merchant'))
trader=ImageOps.contain(trim(merchant),(152,196))
asset('TRADER',trader,*trader.size)
rug=pic('images/npcs/rug/rus.png')
asset('RUG',rug.crop((91,0,1896,1136)),310,200)
for key,path,w,h in [('SHOP_HAND','merchantHand',68,202),('SHOP_SALE','sale_tag/rus',56,50),('SHOP_PURGE','purge/rus',72,102)]:
    asset(key,trim(pic('images/npcs/'+path+'.png')),w,h)
for key in ('blockLeft3','blockBody3','blockRight3','block','reticleArrow','body7','left7','right7'):
    im=ui('combat/'+key)
    asset('HUD_'+key,im,*im.size)
from power_assets import icons,LEGACY
power_icons=list(icons())
for key,im in power_icons[:len(LEGACY)]:
    asset(key,im,*im.size)
city=atlas(Path("cityScene"),"scene")
street=city["bg"].copy()
for key in ("mod/bg1","mod/mg1","mod/floor","mod/ceiling","mod/fg"):
    layer=city[key]
    street.alpha_composite(layer,(0,street.height-layer.height))
asset("CITY_BG",ImageOps.fit(street,(400,240),Image.Resampling.LANCZOS),400,240)
rest=city["campfire"].copy()
rest.alpha_composite(city["mod/campfireKindling"])
asset("CITY_CAMP",ImageOps.fit(rest,(400,240)),400,240)
for name in ("champ","automaton","collector"):asset("MAP_"+name,ui("map/boss/"+name),96,96)
asset("BRONZE_ART",trim(pic('images/monsters/theCity/automaton/orb.png')),72,72)
for name in ("backToBasics","beggar","joust","forgottenAltar","maskedBandits"):
    path="images/events/"+name+".jpg"
    if name=="maskedBandits":
        im=ImageOps.fit(street,(160,160))
        for i,actor in enumerate([43,44,42]):
            p=Image.open(f"build/poses8/{actor}_0_0.png")
            im.alpha_composite(p,(29+51*i-p.width//2,149-p.height))
    else:im=ImageOps.fit(pic(path),(160,160))
    asset("CITY_"+name,im,160,160)
# Keep the chair fixed in screen space, even when both summoned slots are occupied.
court=city['bg'].copy()
for key in ('mod/bg1','mod/mg1','mod/floor','mod/wall','mod/chains','mod/chainsGlow','mod/throne','mod/throneGlow','mod/ceiling','mod/fg'):
    part=city[key]
    court.alpha_composite(part,(0,court.height-part.height))
asset('COURT',ImageOps.fit(court,(400,240),Image.Resampling.LANCZOS),400,240)
for i,n in enumerate(('goldenWing','shrine4','lab','ladyInBlue','library')):
    asset('QUESTION'+str(i),ImageOps.fit(pic('images/events/'+n+'.jpg'),(160,160)),160,160)
# Use the same atlas cut, number baseline and outline as the static card face.
for theme in ('red','colorless','green','blue'):
    for tone,fill in enumerate(('#92ff62','#ff8464')):
        for value in range(7):
            orb=trim(atlas(Path('cardui'),'cardui')['512/card_'+theme+'_orb']).resize((73,73),Image.Resampling.LANCZOS)
            ImageDraw.Draw(orb).text((36,35),str(value),font=font(54),anchor='mm',fill=fill,stroke_width=5,stroke_fill='#241516')
            asset('ENERGY_'+theme+str(tone)+'_'+str(value),orb,40,40)
# Ink on the parchment is flat, without the HUD outline. Bake these static
# titles at 4x and sample once to the actual top-screen coordinates.
event_src=Path('source/events.inc').read_text(encoding='utf-8')
titles=json.loads('['+re.search(r'eventName\[\]=\{([^}]+)\}',event_src)[1]+']')
for i,title_text in enumerate(titles[:33]):
    ribbon=ui('selectBanner').resize((900,180),Image.Resampling.LANCZOS)
    for size in range(64,43,-1):
        f=font(size)
        mask=Image.new('L',(1200,112))
        p=ImageDraw.Draw(mask)
        cursor=8
        for ch in title_text:
            p.text((round(cursor),80),ch,font=f,anchor='ls',fill=255)
            cursor+=f.getlength(ch)+3
        ink=mask.crop(mask.getbbox())
        if ink.width<=480 and ink.height<=53:break
    assert ink.width<=480 and ink.height<=53,title_text
    ribbon.paste('#382116',(450-ink.width//2,70-ink.height//2),ink)
    asset('EVENT_RIBBON'+str(i),ribbon,225,45)
# Separate tables keep the existing baked-pose and item ranges contiguous.
for tag,folder in [('BEYOND','beyondScene'),('ENDING','endingScene')]:
    parts=atlas(Path(folder),'scene')
    bg=parts['bg'].copy()
    rest=parts['campfire'].copy()
    if tag=='BEYOND':
        for layer in ('bg1','c2','i1','floor','ceiling','fg'):
            bg.alpha_composite(parts['mod/'+layer])
        rest.alpha_composite(parts['mod/campfireKindling'])
    asset(tag+'_BG',ImageOps.fit(bg,(400,240)),400,240)
    asset(tag+'_CAMP',ImageOps.fit(rest,(400,240)),400,240)
for name in ('timeeater','awakened','donu','heart'):
    asset('MAP_'+name,ui('map/boss/'+name),128,128)
for name in ('slots','red','green','blue'):
    asset('KEYART_'+name,pic('images/ui/topPanel/key_'+name+'.png'),32,32)
for i,name in enumerate(('falling','moaiHead','winding','orb','secretPortal')):
    asset('BEYOND_EVENT'+str(i),ImageOps.fit(pic('images/events/sphereClosed.png' if name=='orb' else 'images/events/'+name+'.jpg'),(160,160)),160,160)
for i in range(45,65):
    im=Image.open(f'build/rigs/{i}.png').convert('RGBA')
    asset('IDLE_'+str(i),im,*im.size)
for key,im in sorted(atlas(Path('vfx'),'vfx').items()):
    im=trim(im)
    im.thumbnail((160,160),Image.Resampling.LANCZOS)
    asset('FX_'+key.replace('/','_'),im,*im.size)
im=Image.open('build/rigs/67.png').convert('RGBA')
asset('SILENT_IDLE',im,*im.size)
asset('IRON_TITLE',ImageOps.fit(pic('images/ui/charSelect/ironcladPortrait.jpg'),(400,240)),400,240)
asset('SILENT_TITLE',ImageOps.fit(pic('images/ui/charSelect/silentPortrait.jpg'),(400,240)),400,240)
for i in range(1,7):asset('ORB_GREEN'+str(i),pic('images/ui/topPanel/green/layer%d.png'%i),64,64)
asset('MERCHANT_OBJECTS',pic('images/npcs/merchantObjects.png').crop((28,308,468,508)),176,80)
asset('MERCHANT_SPEECH',ImageOps.mirror(pic('images/ui/dialog/speechBubble2.png').crop((76,158,436,414))),144,102)
# Keep existing IDs stable, including the font page.
for hero in ('ironclad','silent','defect','locked','highlight','highlightButton2'):
    button=hero if hero.endswith('2') else hero+'Button'
    asset('SELECT_'+hero,trim(pic('images/ui/charSelect/'+button+'.png')),88,88)
asset('RED_GLASS',pic('images/ui/topPanel/red/layer6.png'),80,80)
for theme in ('red','green'):
    for i in range(1,6):
        asset('SPENT_'+theme+str(i),pic('images/ui/topPanel/'+theme+'/layer%dd.png'%i),64,64)
im=Image.open('build/rigs/68.png').convert('RGBA')
asset('DEFECT_IDLE',im,*im.size)
asset('DEFECT_TITLE',ImageOps.fit(pic('images/ui/charSelect/defectPortrait.jpg'),(400,240)),400,240)
bluecamp=camp.copy()
bluecamp.alpha_composite(pic('images/characters/defect/shoulder.png'))
asset('DEFECT_CAMP',bluecamp,400,240)
for suffix,key in [('', 'ORB_BLUE'),('d','SPENT_blue')]:
    for i in range(1,6):asset(key+str(i),pic('images/ui/topPanel/blue/%d%s.png'%(i,suffix)),64,64)
asset('BLUE_GLASS',pic('images/ui/topPanel/blue/border.png'),64,64)
for name in ('empty1','lightning','frostMid','dark','plasma','frostLeft','frostRight','empty2'):
    asset('SLOT_'+name,pic('images/orbs/'+name+'.png'),48,48)
for i,name in enumerate(('goldenIdol','goldShrine','mausoleum','redMaskTomb','fountain','bonfire','theNest','addict')):
    asset('NEW_EVENT'+str(i),ImageOps.fit(pic('images/events/'+name+'.jpg'),(160,160)),160,160)
asset('MENU_GROUND',title_bottom,320,240)
asset('MENU_LOGO',logo,194,170)
asset('MENU_CLOUD',titleCloud,400,210)
# Preserve the alpha of the settings controls. The original sheet has four panes.
for key in ('toggleButtonBase','toggleButtonOverlay2','slider','sliderBg','selectBox'):
    im=trim(pic('images/ui/option/'+key+'.png'))
    asset('OPT_'+key,im,*im.size)
im=pic('images/ui/option/settingsBackground.png')
asset('OPT_panel',im.crop((335,265,962,602)),320,160)
asset('OPT_gear',trim(pic('images/ui/topPanel/settings.png')),48,48)
for i in range(1,6):
    asset('ARC_'+str(i),pic('images/vfx/defect/lightning_passive_%d.png'%i),72,72)
for part in ['f1','f2','f3','d1','d2','d3','darkEvoke2']:
    im=pic('images/orbs/'+part+'.png')
    asset('PART_'+part,im,*im.size)
# Blank ribbons for localized titles. Language changes never reload card art.
for i,(meta,_) in enumerate(rows):
    color='blue' if 191<=i<266 else 'green' if 115<=i<190 else 'gray' if i>=80 else 'red'
    asset('BLANK'+str(i),card_art(meta,color,blank=True),96,128)
from ui_strings import add_fonts
add_fonts(asset,letters,width)
from event_languages import bake_pages
bake_pages(asset,ids)
motion.emit_clips(poses,ids,asset)
asset('DIALOG_FONT',dialogFont,512,1024)
for name,file,size in [('THOUGHT','largeCircle2',104),('THOUGHT_DOT','smallCircle',32),('SPEAK_UP','speechBubble3',144)]:
    im=pic('images/ui/dialog/'+file+'.png')
    asset(name,im.crop(im.getbbox()),size,110 if name=='SPEAK_UP' else size)
for key in ['Closed','Open']:
    asset('ROOM_ORB_'+key.upper(),pic('images/events/sphere'+key+'.png').crop((145,104,362,428)),78,116)

from depth_layers import scenes
for name,im in scenes():
    asset(name,im,*im.size)

for key,im in power_icons[len(LEGACY):]:asset(key,im,*im.size)
from room_assets import graphics,special_faces,controls
for name,im in controls():asset(name,im,*im.size)
for name,im in special_faces():asset(name,im,96,128)
for name,im in graphics():asset(name,im,*im.size)
from dimensional_assets import icons as dimensional_icons
for name,im in dimensional_icons():asset(name,im,*im.size)
Path('source/art_ids.h').write_text('#pragma once\nenum {\n'+''.join('    %s=%d,\n'%(k,v) for k,v in ids.items())+'    ART_COUNT=%d\n};\n'%(47+len(ids)))
if builder:
    from compiler_assets import finish
    finish(packed,ids)
    raise SystemExit
artpack.write_archive(packed,ids)












import subprocess
with open('romfs/sfx.bin','wb') as sound:
    for name in ['UIHover_v2.wav','CardSelect_v2.ogg','MapSelect_1_v1.ogg','EndTurn_v2.ogg','CardReject_v1.ogg','UIClick_1_v2.wav','ChestOpen_v2.ogg','IronClad_Atk_RR1_v2.ogg','HeavyBlunt_v2.ogg','BlockAtk_v2.ogg','Buff_1_v1.ogg','Debuff_1_v1.ogg','Gold_v1.ogg','ShopRugOpen_v1.ogg','PlayerTurn_v3.ogg']:
        path=next(p for p in jar.namelist() if p.endswith(name))
        pcm=subprocess.check_output(['ffmpeg','-v','error','-i','pipe:0','-t','1.2','-ar','22050','-ac','1','-f','s16le','pipe:1'],input=jar.read(path))
        sound.write(struct.pack('<I',len(pcm))+pcm)
import sys
subprocess.run([sys.executable,"selection_audio.py"],check=True)
subprocess.run([sys.executable,"scene_pack.py"],check=True)

subprocess.run([sys.executable,"watcher_assets.py"],check=True)

import sys,subprocess,struct
from pathlib import Path
sys.path.insert(0,'.testlibs')
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_R0,UC_ARM_REG_PC

dimensions='--dimensions' in sys.argv
scenes='--scenes' in sys.argv or dimensions
tour='--tour' in sys.argv
orbdemo='--orbs' in sys.argv or tour
record='--demo' in sys.argv or orbdemo
tool='arm-none-eabi-'
group_hits='--group-hits' in sys.argv
tool_flags=['-DGROUP_HIT_TEST'] if group_hits else []
slot5_test='--slot5' in sys.argv
if slot5_test:
    tool_flags.append('-DSLOT5_TEST')
campaign='--campaign' in sys.argv
elf='build/campaign27.elf' if campaign else 'build/scenes29.elf' if scenes else 'build/ui_test.elf'
if group_hits:elf='build/group_hits.elf'
if slot5_test:elf='build/slot5_test.elf'
binary=elf[:-4]+'.bin'
subprocess.run([tool+'gcc',*tool_flags,*(['-DDIM_SCENES'] if dimensions else []),*(['-DCAMPAIGN_TEST','-ffunction-sections','-Wl,--gc-sections','source/store.c'] if campaign else []),*(['-DSCENE_TEST'] if scenes else []),*(['-DORB_DEMO','-DTOUR'] if tour else ['-DORB_DEMO'] if orbdemo else ['-DRECORD_DEMO'] if record else []),'-Og' if '--quick' in sys.argv else '-O2','-marm','-march=armv6k','-mfloat-abi=soft','-nostartfiles',
    '-Wl,-Ttext=0x10000,-e,test','ui_test.c','source/layout.c','source/describe.c','source/battle.c','source/data.c','source/cards.c','source/monsters.c','-lm','--specs=nosys.specs','-o',elf],check=True)
subprocess.run([tool+'objcopy','-O','binary',elf,binary],check=True)
addr=struct.unpack_from('<I',Path(elf).read_bytes(),24)[0]
cpu=Uc(UC_ARCH_ARM,UC_MODE_ARM)
cpu.mem_map(0x10000,0x2500000)
cpu.mem_write(0x10000,Path(binary).read_bytes())
from event_languages import languages
for index,code in enumerate(languages):
    data=Path('romfs/lang/'+code+'.bin').read_bytes()
    assert len(data)<=114688
    cpu.mem_write(0x2100000+index*131072,struct.pack('<I',len(data))+data)
for index,code in enumerate(languages[1:]):
    data=Path('romfs/lang/'+code+'.ui').read_bytes()
    assert len(data)+4<=262144
    cpu.mem_write(0x1200000+index*262144,struct.pack('<I',len(data))+data)
cpu.reg_write(UC_ARM_REG_SP,0x1f00000)
cpu.reg_write(UC_ARM_REG_LR,0xff0000)
cpu.emu_start(addr,0xff0000,count=8000000000 if campaign else 4000000000)
assert cpu.reg_read(UC_ARM_REG_PC)==0xff0000
assert cpu.reg_read(UC_ARM_REG_R0)==0,('slot5/tests.inc line' if slot5_test else 'group_hit_checks.inc line' if group_hits else 'campaign27.inc line' if campaign else 'ui_test.c line',cpu.reg_read(UC_ARM_REG_R0))
if slot5_test:
    print('Hermit ARM: 5 unlock tiers (9 cards + 6 relics), A1, Neow 2 + 4 offers, locket swap, legacy preview run, stats, roster, 77 cards / 151 playable variants, 2 languages, center, waves, picks, rewards, shops OK')
    sys.exit(0)
if group_hits:
    print('ARM group-hit scenarios and navigation checks OK')
    sys.exit(0)
if campaign:
    print('A20 Neow to Heart, 52 connected rooms, 54 save loads, 3 keys, 5 boss fights, 693 daily combinations x 4 heroes, 366 dates, midnight rollover, rule and badge text in 25 language packs, A20 custom run, room recovery, records and 12 achievements OK')
    sys.exit(0)
if '--checks-only' in sys.argv:
    print('ARM scene checks OK' if scenes else 'ARM UI and Spire Heart checks OK')
    sys.exit(0)
from PIL import Image,ImageChops,ImageOps
import numpy as np
if not orbdemo and not scenes:print('Act II-IV, A1, seed selection, keys, both endings, nested boss rewards, City events, title, pause, resume, options, status pages, touch, shop, swap, purge, nested relic choices, map potion, 100 routes, forge, Headbutt, Defect, library, events, direct A/B, lethal poison with tempo change, outro, localized choices, pagination, sentry and exhaust FX, sequential orb HP, block, dark, plasma, Fission+, lethal, slider, 122 attack cards x2, 122 enemy attack slots, poison and orb death trails, splits, hand FX, localized menu, cards, items, monsters, compendium, music, banner, merchant, drawing, daily runs, deck scroll, profile, unlock packs, note transfer, fire tooltips, self damage, three queue tempos and ascension OK')
data=Path('romfs/art.bin').read_bytes()
from artpack import textures as decode_archive
textures=[]
for w,h,W,H,raw,compact in decode_archive(data):
    y,x=np.indices((H,W))
    idx=((y//8)*(W//8)+x//8)*64
    for k in range(3):idx+=((x>>k&1)+2*(y>>k&1))<<(2*k)
    if compact:
        pix=np.frombuffer(raw,dtype='<u2')
        a=np.stack([((pix>>k)&15)*17 for k in (0,4,8,12)],axis=1).astype('uint8')
    else:a=np.frombuffer(raw,dtype=np.uint8).reshape(-1,4)
    textures.append(Image.fromarray(a[idx][:h,:w,::-1]))
import re
for mask in ("HALO","HUD_reticleArrow"):
    index=int(re.search(mask+r"=(\d+)",Path('source/art_ids.h').read_text())[1])
    alpha=textures[index].getchannel("A")
    textures[index]=Image.new("RGBA",alpha.size,"white")
    textures[index].putalpha(alpha)
dialog_font=int(re.search(r'DIALOG_FONT=(\d+)',Path('source/art_ids.h').read_text())[1])
script_first=int(re.search(r'SCRIPT0=(\d+)',Path('source/art_ids.h').read_text())[1])
scripts={int(a):int(b) for a,b in re.findall(r'SCRIPT(\d+)=(\d+)',Path('source/art_ids.h').read_text())}
extra_first=int(Path('source/font_pages.h').read_text().split()[2])
p=0x200000
results=Image.new('RGBA',(810,1490),'#060913')
showcase=Image.new('RGBA',(810,990),'#060913')
act=showcase.copy()
controls=act.copy()
responses=act.copy()
cardShots=act.copy()
localShots=act.copy()
extraShots=[act.copy() for _ in range(10)]
roomShots=act.copy()
detailShots=Image.new('RGBA',(810,740),'#080d18')
orbShots=act.copy()
langShots=act.copy()
defect=act.copy()
encounters=act.copy()
menuShots=act.copy()
finalShots=Image.new("RGBA",(810,490),"#060a11")
economy=act.copy()
polish=act.copy()
city=act.copy()
revision=act.copy()
campaign=act.copy()
extras=act.copy()
vfx=act.copy()
silent=act.copy()
bosses=act.copy()
visual=act.copy()
strike=Image.new('RGBA',(6*180,3*140),'black')
def record_to(name):
    return subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgba','-s','400x490','-r','30','-i','pipe:0','-vf','scale=800:980:flags=lanczos','-pix_fmt','yuv420p','-c:v','libx264','-crf','16','-movflags','+faststart',name],stdin=subprocess.PIPE)
if record:clip=record_to('build/orbs.mp4' if orbdemo else 'build/act-demo.mp4')
review=act.copy()
depth=Image.new('RGBA',(810,990),'#060913')
pulses=[]
scene_tags='Menu Resume Hello Gifts Granted Merchant Buy BuyLong Boss Camp Hammer1 Hammer2 Hammer3 Embers Silent Defect Slain Stats SilentSlain DefectSlain Birds TipPotion TipRelic Asc20 Double20 Daily Practice Custom History Inventory Statistics Badges Logo Team Opening Credits MenuZH CreditsZH VictoryCredits Options31 Controls31 First31 Asc31 Library31 Relics31 Potions31 Port31 Seed31 Hints32 Linked32 Rules32 Pause32'.split()
if dimensions:scene_tags='Coin Focus Pay Token Device Rest Neutral Curses'.split()
for i in range(766 if scenes else 0,480 if orbdemo else 60+(2040 if record else 706+2*len(scene_tags))):
    additive=False
    im=Image.new('RGBA',(320 if i%2 else 400,240),'#080d18')
    while True:
        id,x,y,w,h,a,c,alpha=struct.unpack('<i5fIf',cpu.mem_read(p,32));p+=32
        if id==-2:
            assert not additive
            break
        if id in (-3,-4):
            assert additive==(id==-4)
            additive=id==-3
            continue
        if min(w,h)<.5:continue
        size=(round(w),round(h))
        if id==-1:s=Image.new('RGBA',size,'white')
        elif id<=-10:
            k=-id-10
            sheet=dialog_font if c==0x263744 else 76
            if k>=extra_first:
                sheet=scripts[(k-extra_first)//224]
                k=(k-extra_first)%224
            u,v=k%16*32,k//16*36
            s=textures[sheet].crop((u,v,u+32,v+36))
        elif id>=10000:
            s=ImageOps.contain(textures[id-10000],size)
            if a==100:s=ImageOps.mirror(s);a=0
            size=s.size;x-=s.width/2;y-=s.height
        else:s=textures[id]
        s=s.resize(size,Image.Resampling.BILINEAR)
        if a:
            s=s.rotate(-a*57.2958,Image.Resampling.BILINEAR,expand=True)
            x+=(w-s.width)/2;y+=(h-s.height)/2
        s=ImageChops.multiply(s,Image.new('RGBA',s.size,(c>>16,c>>8&255,c&255,round(alpha*255))))
        if additive:
            # Source alpha times source RGB, plus the unmodified destination.
            contribution=Image.new('RGB',im.size)
            contribution.paste(s,(round(x),round(y)),s.getchannel('A'))
            im=ImageChops.add(im,contribution.convert('RGBA'))
        else:
            im.alpha_composite(s,(round(x),round(y)))
    if not record and i>=330:
        if i>=766:
            if not i%2:
                scene_image=Image.new('RGB',(400,483),'#060913')
                scene_image.paste(im,(0,0))
            else:
                scene_image.paste(im,(40,243))
                scene_image.save('build/scene-'+scene_tags[(i-766)//2]+'.png')
            continue
        if i>=574:
            if i%2:pulses.append(im)
            if i==765:
                assert len(pulses)==96
                for n,frame in enumerate(pulses):
                    frame.save('build/turn-%02d.png'%n)
                pulses[0].save("Polish0922-Turn.gif",save_all=True,append_images=pulses[1:],loop=0,duration=[30,30,40]*32,disposal=2)
            continue
        if i>=554:
            idx=i-554
            tag=["RU","EN","FR","JA","ZH"][idx//4]+["Story","Action","Reaction","Report"][idx%4]
            im.save("Polish0922-"+tag+".png")
            continue
        if i>=540:
            suffix=['','Items','','Relics2','Upgrade','','MatchTop','Match','SpinTop','Spin','WheelTop','Wheel','Arena','ArenaChoice'][i-540]
            if suffix:im.save('Polish0922-'+suffix+'.png')
            continue
        if i>=532:
            if i%2==0:im.save('Polish0922-'+['Hyper','Blizzard','Prism','Claw'][(i-532)//2]+'.png')
            continue
        if i>=520:
            if i<=525 or i%2==0:im.save('Polish0922-'+['MapTop','MapBottom','Collector','Deal','Heart','Toss','Guard','','Fade','','Split',''][i-520]+'.png')
            continue
        if i>=516:
            if i in (517,518):im.save('Polish0922-'+('Scroll' if i==517 else 'Energy')+'.png')
            continue
        if i>=508:
            if i!=509:im.save('Polish0922-'+{508:'Generated',510:'Damage',511:'Relic',512:'Heal',513:'Values',514:'Swap',515:'Slots'}[i]+'.png')
            continue
        if i>=502:
            if i%2:im.save('Polish0922-'+{503:'EndReady',505:'EndNormal',507:'EndWarning'}[i]+'.png')
            continue
        if i>=358:
            if i==358:
                gifts=subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgba','-s','400x240','-r','60','-i','pipe:0','-vf','scale=800:480:flags=lanczos','-pix_fmt','yuv420p','-movflags','+faststart','Polish0922-Gains.mp4'],stdin=subprocess.PIPE)
            if not i%2:gifts.stdin.write(im.tobytes())
            if i==501:
                gifts.stdin.close()
                assert gifts.wait()==0
            continue
        if i>=356:
            if i==357:im.save('Polish0922-Hand.png')
            continue
        if i>=340:
            j=i-340
            if not j%2:depth.alpha_composite(im,(j%4//2*410,j//4*250))
            if i==355:depth.save('Polish0922-Depth.png')
            continue
        if i>=338:continue
        j=i-330
        review.alpha_composite(im,((j//2%2)*410+(j%2)*40,(j//4)*500+(j%2)*250))
        if i==337:review.save("Polish0922-Review.png")
        continue
    if orbdemo:
        if not i%2:
            pair=Image.new('RGBA',(400,490),'#060913')
            pair.alpha_composite(im,(0,0))
        else:
            pair.alpha_composite(im,(40,250))
            clip.stdin.write(pair.tobytes())
        continue
    if i==1620:
        clip.stdin.close()
        assert clip.wait()==0
        clip=record_to('build/collector-demo.mp4')
    if i==1020:
        clip.stdin.close()
        assert clip.wait()==0
        clip=record_to('build/city-demo.mp4')
    if i==420:
        clip.stdin.close()
        assert clip.wait()==0
        clip=record_to('build/polish-demo.mp4')
    if i>=250 and not record:
        j=(i-250)%8
        extraShots[(i-250)//8].alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=242 and not record:
        j=i-242
        roomShots.alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=230 and not record:
        j=(i-230)//2
        if not i%2:detailShots.alpha_composite(im,(j%2*410,j//2*250))
    elif i>=222 and not record:
        j=i-222
        localShots.alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=214 and not record:
        j=i-214
        orbShots.alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=206 and not record:
        j=i-206
        langShots.alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=190 and not record:
        j=(i-190)%8
        (responses if i<198 else cardShots).alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=186 and not record:
        j=i-186
        finalShots.alpha_composite(im,(j//2*410+40*(j%2),(j%2)*250))
    elif i>=178 and not record:
        j=i-178
        menuShots.alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=162 and not record:
        j=(i-162)%8
        (defect if i<170 else encounters).alpha_composite(im,(j%4//2*410+40*(j%2),(j//4)*500+(j%2)*250))
    elif i>=154 and not record:
        controls.alpha_composite(im,((i-154)%4//2*410+40*(i%2),((i-154)//4)*500+(i%2)*250))
    elif i>=136 and not record:
        if i<148 or i==150:
            if i%2==0:
                j=(i-136)//2 if i<148 else 7
                bosses.alpha_composite(im,((j%2)*410,(j//2)*250))
        if i==148:bosses.alpha_composite(im,(0,750))
        if i in (148,149,152,153):
            visual.alpha_composite(im,((410 if i<150 else 0)+40*(i%2),250*(i%2)))
    elif i>=100 and not record:
        if i%2==0:
            j=(i-100)//2
            strike.alpha_composite(im.crop((197,72,377,212)),(j%6*180,j//6*140))
    elif i>=92 and not record:silent.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-92)//4)*500+(i%2)*250))
    elif i>=76 and not record:
        if i%2==0:vfx.alpha_composite(im,((i%4//2)*410,((i-76)//4)*250))
    elif i>=68 and not record:extras.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-68)//4)*500+(i%2)*250))
    elif i>=60 and not record:campaign.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-60)//4)*500+(i%2)*250))
    elif i>=60:
        if i%2==0:
            pair=Image.new('RGBA',(400,490),'#060913')
            pair.alpha_composite(im,(0,0))
        else:
            pair.alpha_composite(im,(40,250))
            clip.stdin.write(pair.tobytes())
    elif i>=52:revision.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-52)//4)*500+(i%2)*250))
    elif i>=44:city.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-44)//4)*500+(i%2)*250))
    elif i>=36:polish.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-36)//4)*500+(i%2)*250))
    elif i>=28:economy.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-28)//4)*500+(i%2)*250))
    elif i>=20:act.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-20)//4)*500+(i%2)*250))
    elif i>=12:showcase.alpha_composite(im,((i%4//2)*410+40*(i%2),((i-12)//4)*500+(i%2)*250))
    else:results.alpha_composite(im,((i%4//2)*410+40*(i%2),(i//4)*500+(i%2)*250))
if orbdemo:
    clip.stdin.close()
    assert clip.wait()==0
    # The ARM renderer logs the same cue IDs as the console. Approximate the
    # hardware mix with three rotating orb voices, cutting tails on reuse.
    bank=Path('romfs/sfx.bin').read_bytes()
    pcm=[];pos=0
    while pos<len(bank):
        size=struct.unpack_from('<I',bank,pos)[0];pos+=4
        pcm.append(np.frombuffer(bank[pos:pos+size],dtype='<i2'));pos+=size
    mix=np.zeros((24,8*22050),dtype=np.float32)
    log=np.frombuffer(cpu.mem_read(0x1900000,257*4),dtype='<u4')
    print('Audio cues (frame, id)',[(int(v)>>8,int(v)&255) for v in log[1:1+log[0]]])
    voice=0
    for v in log[1:1+log[0]]:
        cue=int(v)&255;start=(int(v)>>8)*22050//60
        ch=cue
        if cue>=20:
            ch=20+voice%3;voice+=1
        data=pcm[cue][:mix.shape[1]-start]
        mix[ch,start:]=0
        mix[ch,start:start+len(data)]=data*(.12 if cue==0 else .32 if cue>6 else .456)
    if tour:
        for i,key in enumerate((2,10)):
            raw=Path(f'romfs/music/{key}.ima').read_bytes()[:48*1024]
            wav=struct.pack('<4sI4s4sIHHIIHHHH4sI',b'RIFF',len(raw)+40,b'WAVE',b'fmt ',20,17,1,22050,11063,1024,4,2,2041,b'data',len(raw))+raw
            song=subprocess.check_output(['ffmpeg','-v','error','-i','pipe:0','-f','s16le','pipe:1'],input=wav)
            u=np.arange(88200)/22050
            mix[23,i*88200:(i+1)*88200]=np.frombuffer(song,'<i2')[:88200]*.174*np.minimum(u/.36,(4-u)/.22).clip(0,1)
    audio=mix.sum(axis=0).clip(-32768,32767).astype('<i2')
    subprocess.run(['ffmpeg','-loglevel','error','-y','-i','build/orbs.mp4','-f','s16le','-ar','22050','-ac','1','-i','pipe:0','-c:v','copy','-c:a','aac','-movflags','+faststart','Polish0922-Tour.mp4' if tour else 'Polish0922-Orbs.mp4'],input=audio.tobytes(),check=True)
    sys.exit(0)
if scenes:
    print('Paired scene captures OK',len(scene_tags))
    sys.exit(0)
results.save('build/check.png')
showcase.save('build/cards.png')
act.save('build/act.png')
economy.save('build/economy.png')
polish.save('build/polish.png')
city.save('build/city.png')
revision.save('build/revision.png')
if not record:
    vfx.save('build/Effects09.png')
    silent.save('Polish0922-Combat-Preview.png')
    bosses.save('Polish0922-Combat-Battles.png')
    visual.alpha_composite(silent.crop((0,0,400,490)),(0,500))
    visual.alpha_composite(silent.crop((410,0,810,490)),(410,500))
    visual.save('Polish0922-Combat-Heroes.png')
    controls.save('Polish0922-Combat-Controls.png')
    defect.save('Polish0922-Preview.png')
    encounters.save('Polish0922-Events.png')
    responses.save('Polish0922-Choices.png')
    cardShots.save('Polish0922-FX.png')
    localShots.save('Polish0922-Locales.png')
    extraShots[0].save("Polish0922-Menu.png")
    extraShots[1].save("Polish0922-Map.png")
    extraShots[2].save("Polish0922-Controls.png")
    extraShots[3].save("Polish0922-Progress.png")
    extraShots[4].save("Polish0922-World.png")
    extraShots[5].save("Polish0922-Extras.png")
    extraShots[9].save("Polish0922-Defect.png")
    extraShots[8].save("Polish0922-Relics.png")
    extraShots[7].save("Polish0922-Guide.png")
    extraShots[6].save("Polish0922-Formation.png")
    roomShots.save('Polish0922-Rooms.png')
    detailShots.save('Polish0922-Details.png')
    orbShots.save('Polish0922-Orbs.png')
    langShots.save('Polish0922-Languages.png')
    menuShots.save('Polish0922-UI.png')
    finalShots.save('Polish0922-Select.png')
    strike.save('build/strike09.png')
if not record:extras.save('build/Regression09-Extras.png')
if not record:campaign.save('build/Regression09-Preview.png')
if record:
    clip.stdin.close()
    assert clip.wait()==0

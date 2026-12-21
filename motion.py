"""Bake one opaque pose per sample. All clips share the idle origin and world scale."""
import json
from pathlib import Path
from PIL import Image
import numpy as np

ACTORS='slimeS louseRed cultist nobGremlin boss/guardian jawWorm blueSlaver redSlaver sentry lagavulin fungi looter slimeM slimeL angryGremlin fatGremlin femaleGremlin thiefGremlin slimeAltS slimeAltM louseGreen slimeAltL wizardGremlin boss/slime hero byrd/flying chosen sphere looterAlt shellMonster tank healer snakePlant reptile stabBook gremlinleader slaverMaster champ automaton collector torchHead byrd/grounded bear pointy romeo'.split()
CLIPS=[['idle','idle_2','waving','animation','idle_flap'],['hit','damage'],['attack','chomp','rear','rally','halberd_slam'],['defensive','idle_1','idle closed'],['debuff','tailslam','call','attack_2']]

EXTRA='orbWalker spiker exploder repulser darkling spireGrowth transient maw spaghetti head nemesis mage mage_dagger timeEater awakenedOne donu deca shield spear heart merchant neow'.split()
RIGS=ACTORS+EXTRA+["silent","defect","watcher"]
def rig_folder(i,name):
    if name=="watcher":return Path("images/characters/watcher/idle")
    if name=="defect":return Path("images/characters/defect/idle")
    if name=="silent":return Path("images/characters/theSilent/idle")
    if i==24:return Path('images/characters/ironclad/idle')
    if name in ('heart','merchant','neow'):return Path('images/npcs')/name
    area='theBottom' if i<25 or name=='jawWorm' else 'theCity' if i<45 else 'theEnding' if name in ('shield','spear') else 'theForest'
    return Path('images/monsters')/area/name

def bake(read,spine,only=None):
    names=ACTORS
    root=Path('build/poses8')
    root.mkdir(exist_ok=True)
    result=[]
    for actor,name in enumerate(names):
        if only is not None and actor!=only:continue
        index=root/f'{actor}.json'
        if index.exists():
            result.append(json.loads(index.read_text()))
            continue
        folder=Path('images/characters/ironclad/idle') if name=='hero' else Path('images/monsters/theBottom')/name
        if actor>=25:folder=Path('images/monsters/theCity')/name
        stem=folder.name if folder.parent.name=='byrd' else 'skeleton'
        anim=json.loads(read((folder.parent if stem!='skeleton' else folder)/(stem+'.json')))['animations']
        lookup={k.lower():k for k in anim}
        row=[]
        for key,keys in enumerate(CLIPS):
            pose=next((lookup[k] for k in keys if k in lookup),None)
            if not pose:
                row.append(None)
                continue
            duration=max(t[-1].get('time',0) for b in anim[pose]['bones'].values() for t in b.values())
            rate=16 if actor==24 else 12
            n=max(8,min(160 if actor<25 else 80,round(duration*rate))) if key in (0,3) else max(8,min(26,round(duration*24)))
            frames=[]
            for i in range(n):
                im,_=spine(folder,i/n,pose)
                box=im.getbbox()
                if box:frames.append((im.crop(box),box))
            if not frames and key:
                row.append(None)
                continue
            left,top,right,bottom=[op(b[j] for _,b in frames) for j,op in enumerate((min,min,max,max))]
            if key==0:
                ref=(left+right)/2,bottom,right-left,bottom-top
            scale=min(126/(right-left),126/(bottom-top))
            w,h=max(1,round((right-left)*scale)),max(1,round((bottom-top)*scale))
            for i,(im,box) in enumerate(frames):
                frame=Image.new('RGBA',(right-left,bottom-top))
                frame.paste(im,(box[0]-left,box[1]-top))
                frame.resize((w,h),Image.Resampling.LANCZOS).save(root/f'{actor}_{key}_{i}.png',compress_level=1)
            row.append([len(frames),round(duration*60),round(((right+left)/2-ref[0])*scale,3),round((bottom-ref[1])*scale,3),round(scale*ref[2],3),round(scale*ref[3],3)])
        print('baked',name,[x[0] if x else 0 for x in row],flush=True)
        index.write_text(json.dumps(row))
        result.append(row)
    return result

def emit_clips(rows,ids,asset):
    contact=[]
    table=['// First frame, count, duration in ticks, pivot offsets and idle bounds.',
           'typedef struct {int start,n,ticks;float dx,dy,w,h;} Motion;',
           'static const Motion poses[][5]={']
    for a,row in enumerate(rows):
        line=[]
        for k,clip in enumerate(row):
            if clip is None:
                line.append('{0}')
                continue
            start=47+len(ids)
            for j in range(clip[0]):
                im=Image.open(f'build/poses8/{a}_{k}_{j}.png')
                # Older Spine models carry a separate black floor ellipse in the
                # exported pose. Suppress that layer in the foot band only. The
                # scene draws a stationary contact shadow independently of recoil.
                pixels=np.array(im)
                base=pixels[-max(8,im.height//4):]
                rgb=base[:,:,:3].astype(np.int16)
                dark=(rgb.max(axis=2)<16)&(np.ptp(rgb,axis=2)<6)
                base[dark,3]//=8
                im=Image.fromarray(pixels)
                # Ignore the transparent atlas padding and Lanczos fringe.
                # Use the lowest row with a solid contact pixel, per pose.
                alpha=im.getchannel('A').point(lambda p:255 if p>=112 else 0)
                bounds=alpha.getbbox()
                contact.append(im.height-bounds[3] if bounds else 0)
                asset(f'POSE{a}_{k}_{j}',im,*im.size)
            line.append('{'+','.join(map(str,[start]+clip))+'}')
        table.append('    {'+','.join(line)+'},')
    Path('source/contacts.h').write_text('static const unsigned char sole[]={\n'+'\n'.join(','.join(map(str,contact[i:i+48]))+',' for i in range(0,len(contact),48))+'\n};\n')
    Path('source/poses.h').write_text('\n'.join(table+['};','']))

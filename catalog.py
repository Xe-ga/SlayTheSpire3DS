"""Read the Ironclad card catalog and stat changes from the supplied desktop JAR."""
from card_source import scan,jar
from pathlib import Path
import json,re,sys
from collections import Counter

# Existing save IDs are stable even if the order of classes in the JAR changes.
legacy='strike defend twin_strike iron_wave clothesline bash pommel_strike shrug_it_off cleave inflame metallicize seeing_red intimidate bludgeon impervious demon_form thunder_clap body_slam heavy_blade limit_break pummel uppercut shockwave offering anger flex perfected_strike sword_boomerang battle_trance bloodletting disarm entrench reaper feed'.split()
ru=json.loads(jar.read('localization/rus/cards.json').decode('utf-8-sig'))
def num(token):return -1 if token=='m1' else int(token)
def stat(ops,field,default=0):
    return num(ops[ops.index(field)-1]) if field in ops else default
def desc(d):
    d=d.replace('[W]','[G]').replace('[B]','[G]').replace('всю [G]', 'всю энергию').replace('[G] [G] [G]','3 энергии').replace('[G] [G]','2 энергии').replace('[G]','1 энергию').replace(' ,',',')
    return ' '.join(d.replace('1 1 энергию','1 энергию').replace(' NL ',' ').replace('[R]','эн.').replace('[G]','эн.').replace('[E]','эн.').replace('*','').split())
def neutral():
    from card_source import io,ClassFile,code
    for path in sorted(jar.namelist()):
        if '/cards/colorless/' not in path or not path.endswith('.class') or chr(36) in path:continue
        cf=ClassFile(io.BytesIO(jar.read(path)))
        m={f.name.value:code(cf,f) for f in cf.methods if f.code}
        if m['<init>'][9] in ('UNCOMMON','RARE'):yield path,m

def purple_rows():
    from card_source import io,ClassFile,code
    cf=ClassFile(io.BytesIO(jar.read("com/megacrit/cardcrawl/helpers/CardLibrary.class")))
    live=max((code(cf,m) for m in cf.methods if m.name.value=='addPurpleCards'),key=len)
    for name,m in scan('purple'):
        if name in live:yield name,m
    for name in "Beta Omega Smite Safety Miracle Insight ThroughViolence Expunger BecomeAlmighty FameAndFortune LiveForever".split():
        p=next(p for p in jar.namelist() if '/cards/' in p and p.endswith('/'+name+'.class'))
        cf=ClassFile(io.BytesIO(jar.read(p)))
        yield name,{m.name.value:code(cf,m) for m in cf.methods if m.code}

def extract(gray=False,green=False,blue=False,purple=False):
    cards={}
    for name,m in (purple_rows() if purple else neutral() if gray else scan("blue" if blue else "green" if green else "red")):
        if blue and name=="Impulse":continue # unregistered prototype
        c=[x for x in m['<init>'] if x!='dup_x1']; u=m['upgrade']
        assert c[8]==('COLORLESS' if gray or c[0]=='Shiv' or purple and c[9]=='SPECIAL' else 'PURPLE' if purple else 'BLUE' if blue else 'GREEN' if green else 'RED')
        path=c[3].split('/')[-1]
        loc=ru[c[0]]
        r=dict(asset=path,name=loc['NAME'],type=c[7],rarity=c[9].replace('BASIC','STARTER'),target=c[10],cost=num(c[4]),desc=desc(loc['DESCRIPTION']),
               exhaust=stat(c,'=exhaust'),ethereal=stat(c,'=isEthereal'),innate=stat(c,'=isInnate'),strike=int('STRIKE' in c))
        for field,key in [('Damage','damage'),('Block','block'),('MagicNumber','magic')]:
            r[key]=1 if path=='genetic_algorithm' and key=='block' else 4 if path=='shiv' and key=='damage' else stat(c,'=base'+field)
        p=r.copy()
        for field,key in [('Damage','damage'),('Block','block'),('MagicNumber','magic')]:
            p[key]+=4 if path=='searing_blow' and key=='damage' else stat(u,'upgrade'+field)
        if path=='halt':p['magic']=14
        if path=='expunger':r['magic']=p['magic']=1
        p['exhaust']=stat(u,'=exhaust',r['exhaust'])
        p['ethereal']=stat(u,'=isEthereal',r['ethereal'])
        p['innate']=stat(u,'=isInnate',r['innate'])
        p['cost']=3 if path=='blood_for_blood' else stat(u,'upgradeBaseCost',r['cost'])
        if 'UPGRADE_DESCRIPTION' in u:p['desc']=desc(loc['UPGRADE_DESCRIPTION'])
        p['name']+='+'
        cards[path]=(r,p)
    if purple:
        assert len(cards)==86
        return [cards[k] for k in sorted(cards,key=lambda k:cards[k][0]['rarity']=='SPECIAL')]
    if green:
        assert len(cards)==76
        return [cards[n] for n in sorted(set(cards)-{'shiv'})+['shiv']]
    if blue:assert len(cards)==75
    if gray or blue:return [cards[n] for n in sorted(cards)]
    return [cards[n] for n in legacy+sorted(set(cards)-set(legacy))]
def generate():
    rows=extract()
    assert len(rows)==75
    for key in ['Wound','Dazed','Burn','Slimed','Void']:
        loc=ru[key]
        r=dict(asset="ascenders_bane" if key=="AscendersBane" else key.lower(),name=loc['NAME'],desc=desc(loc['DESCRIPTION']),type='STATUS',rarity='SPECIAL',target='NONE',cost=1 if key=='Slimed' else -2,
               exhaust=int(key=='Slimed'),ethereal=int(key in ('Dazed','Void')),innate=0,strike=0,damage=0,block=0,magic=2 if key=='Burn' else 0)
        plus=dict(r,name=r['name']+'+',magic=4,desc=desc(loc['UPGRADE_DESCRIPTION'])) if key=='Burn' else r
        rows.append((r,plus))
    rows.extend(extract(True))
    rows.extend(extract(green=True))
    rows.extend(extract(blue=True))
    r=dict(asset="ritual_dagger",name=ru["RitualDagger"]["NAME"],desc="Наносит !D! урона. При добивании навсегда +!M! к урону этой карты. Сжигается.",type="ATTACK",rarity="SPECIAL",target="ENEMY",cost=1,exhaust=1,ethereal=0,innate=0,strike=0,damage=15,block=0,magic=3)
    rows.append((r,dict(r,name=r["name"]+"+",magic=5)))
    for key,asset in [('Bite','bite'),('Ghostly','apparition'),('J.A.X.','jax')]:
        loc=ru[key]
        r=dict(asset=asset,name=loc['NAME'],desc=desc(loc['DESCRIPTION']),type='ATTACK' if asset=='bite' else 'SKILL',
               rarity='SPECIAL',target='ENEMY' if asset=='bite' else 'SELF',cost=int(asset!='jax'),exhaust=int(asset=='apparition'),
               ethereal=int(asset=='apparition'),innate=0,strike=0,damage=7 if asset=='bite' else 0,block=0,magic=2 if asset!='apparition' else 1)
        rows.append((r,dict(r,name=r['name']+'+',desc=desc(loc.get('UPGRADE_DESCRIPTION',loc['DESCRIPTION'])),
                            damage=8 if asset=='bite' else 0,magic=3 if asset!='apparition' else 1,ethereal=0)))
    for key in ("Injury","Regret","Decay","Writhe","Doubt","Shame","Parasite","Pain","Clumsy","Normality","Necronomicurse","AscendersBane"):
        loc=ru[key]
        r=dict(asset="ascenders_bane" if key=="AscendersBane" else key.lower(),name=loc['NAME'],desc=desc(loc['DESCRIPTION']),type='STATUS',rarity='SPECIAL',target='NONE',cost=-2,
               exhaust=0,ethereal=int(key in ("Clumsy","AscendersBane")),innate=int(key=="Writhe"),strike=0,damage=0,block=0,magic=0)
        rows.append((r,r))
    rows.extend(extract(purple=True))
    # Append special curses so existing save IDs (including Watcher) stay stable.
    for key,asset in [('CurseOfTheBell','curse_of_the_bell'),('Pride','pride')]:
        loc=ru[key]
        active=int(key=='Pride')
        r=dict(asset=asset,name=loc['NAME'],desc=desc(loc['DESCRIPTION']),type='STATUS',rarity='SPECIAL',target='NONE',
               cost=1 if active else -2,exhaust=active,ethereal=0,innate=active,strike=0,damage=0,block=0,magic=0)
        rows.append((r,r))
    def init(r):
        flags=[int(r['target'] in ('ENEMY','SELF_AND_ENEMY')),int(r['target']=='ALL_ENEMY')]+[r[k] for k in ['exhaust','ethereal','innate','strike','damage','block','magic']]
        return '    {'+','.join([json.dumps(r['name'],ensure_ascii=False),json.dumps(r['desc'],ensure_ascii=False),str(r['cost']),'T_'+r['type'],'R_'+r['rarity']]+list(map(str,flags)))+'},'
    ids=[('K_' if i>=368 else 'W_' if i>=282 else 'K_' if i>269 else 'S_' if i>=266 else 'D_' if i>=191 else 'G_' if i>=115 else 'C_')+r['asset'].upper() for i,(r,_) in enumerate(rows)]
    enum='#pragma once\nenum CardId {\n'+''.join(f'    {n}={i},\n' for i,n in enumerate(ids))+'    CARD_TOTAL\n};\n'
    content=''
    for i,table in enumerate(('CARDS','PLUS')):
        content+='const CardDef '+table+'[CARD_TOTAL]={\n'+'\n'.join(init(pair[i]) for pair in rows)+'\n};\n'
    content+='const int CARD_COUNT=C_WOUND;\n'
    return rows,{'source/card_ids.h':enum,'source/catalog.inc':content}
if __name__=='__main__':
    rows,files=generate()
    for path,content in files.items():
        if '--check' in sys.argv:assert Path(path).read_text(encoding='utf8')==content,path
        else:Path(path).write_text(content,encoding='utf8')
    print(Counter(r['rarity'] for r,_ in rows))



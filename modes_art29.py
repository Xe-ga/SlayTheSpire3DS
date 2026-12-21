"""Add the two-screen mode UI to the existing archive, preserving the first 8161 IDs."""
from pathlib import Path
from spine_source import atlas,pic
from power_assets import append_art
from PIL import Image
# Badge order follows badgeNames. Use both authored states from the same atlas.
BADGES='youAreNothing comeAtMe guardian perfect luckyDay powerful infinity jaxxed 0 theEnding 20 eternal_one'.split()
RULES='heirloom shiny flight lethal_enemies binary tough_enemies gold uncertain_future diverse brewmaster endless colossus'.split()
NEW_RULES='all_star specialized chimera restless_journey colorless slow_start certain_future vintage cursed_run deadly_events midas night_terrors'.split()
HUD={'TIME':'timerIcon','SCORE':'leaderboards/score','CHAIN':'leaderboards/chain',
     'RULE':'reward/rewardListItemPanel','DIV':'lineBreak','TICK':'tick','BOX':'checkbox',
     'BAR':'selectionBox','RIGHT':'charSelect/tinyRightArrow','LEFT':'charSelect/tinyLeftArrow'}
def build():
    for name,path,size in [('MEGA30','megaCrit',224),('CREDITS30','ui/credits_logo/eng',180),('CREDITS30_ZH','ui/credits_logo/zhs',180)]:
        yield name,pic(Path('images')/(path+'.png')).resize((size,size),Image.Resampling.LANCZOS)
    yield 'TITLE30_ZH',pic(Path('images/ui/title_logo/zhs.png')).resize((304,108),Image.Resampling.LANCZOS)
    # Same framing as title_layers.title_views, retained as three independent
    # surfaces so that the tower, sky and cloud banks can move at different rates.
    title=atlas(Path('title'),'title')
    sky=title['jpg/sky'].resize((1920,1880),Image.Resampling.LANCZOS).crop((0,306,1920,1446))
    clouds=Image.new('RGBA',(1920,1140))
    for j in (2,5,7,10,12):
        clouds.alpha_composite(title['midCloud'+str(j)],(0,320))
    for j in (1,3,6):
        clouds.alpha_composite(title['topCloud'+str(j)],(0,-180))
    for name,layer in [('SKY',sky),('SPIRE',title['mg3Top']),('CLOUDS',clouds)]:
        yield 'TITLE30_'+name,layer.resize((408,240),Image.Resampling.LANCZOS)
    grid=atlas(Path('achievements'),'achievements')
    assert len(grid)==92
    for j,mode in enumerate(['locked','unlocked']):
        for i,name in enumerate(BADGES):
            yield f'BADGE29_{12*j+i}',grid[mode+'/'+name].resize((64,64),Image.Resampling.LANCZOS)
    for i,name in enumerate(RULES):
        yield f'MOD29_{i}',pic(Path('images/ui/topPanel/gold.png') if name=='gold' else Path('images/ui/run_mods')/(name+'.png'))
    for name,path in HUD.items():
        src=pic(Path('images/ui')/(path+'.png'))
        src.thumbnail((256,64),Image.Resampling.LANCZOS)
        yield 'DAY29_'+name,src
    for i,name in enumerate(NEW_RULES):
        yield f'MOD32_{i}',pic(Path('images/ui/run_mods')/(name+'.png'))
    for i,name in enumerate('red green blue purple greed controlled_chaos elite_swarm draft sealed_deck'.split()):
        yield f'MOD33_{i}',pic(Path('images/ui/run_mods')/(name+'.png'))
if __name__=='__main__':
    from ui_strings import add_fonts
    chars,widths=[list(map(int,line.split('{')[1].split('}')[0].split(','))) for line in Path('source/glyphs.h').read_text().splitlines()]
    n=int(Path('source/font_pages.h').read_text().split()[2])
    fonts=[]
    add_fonts(lambda name,im,w,h:fonts.append((name,im)),chars[:n],widths[:n])
    append_art(fonts,compact=True)
    append_art(build())
    from struct import unpack_from
    glyphs=set(map(int,Path('source/glyphs.h').read_text().split('}')[0].split('{')[1].split(',')))
    for path in Path('romfs/lang').glob('*.ui'):
        buf=path.read_bytes()
        count=unpack_from('<I',buf,4)[0]
        used=set(map(ord,buf[8+count*8:].decode('utf-8')))-{0}
        assert used<=glyphs,(path,used-glyphs)
    print("All UI glyphs are packed")

"""Append purple cards and character resources without renumbering older assets."""
from power_assets import append_art
from card_art import card_art,trim,font,card_layer
from catalog import generate
from spine_source import pic
from PIL import Image,ImageOps,ImageDraw
from items import relics,potions
from room_assets import fetch
L=Image.Resampling.LANCZOS
def flat(im,col):
    out=Image.new('RGBA',im.size,col)
    out.putalpha(im.getchannel('A'))
    return out
def assets():
    for j,(r,p) in enumerate(generate()[0][282:368]):
        for k,meta in enumerate((r,p,r)):
            yield 'WF'+str(j*3+k),card_art(meta,'purple' if j<75 else 'gray',k==1,k==2).resize((96,128),L)
    for j,row in enumerate(relics[166:175]):
        yield 'WI'+str(j),ImageOps.pad(trim(pic('images/relics/'+row[-1])),(52,52),L)
    for j,row in enumerate(potions[39:]):
        base='images/potion/'+row[-1].lower()+'/'
        im=flat(pic(base+'outline.png'),'#19212b')
        im.alpha_composite(flat(pic(base+'liquid.png'),('#ffd66b','#b96bde','#ffe1ff')[j]))
        im.alpha_composite(pic(base+'body.png'))
        yield 'WP'+str(j),ImageOps.pad(trim(im),(48,48),L)
    for j,fill in enumerate(('#92ff62','#ff8464')):
        for v in range(7):
            orb=trim(card_layer('card_purple_orb')).resize((73,73),L)
            ImageDraw.Draw(orb).text((36,35),str(v),font=font(54),anchor='mm',fill=fill,stroke_width=5,stroke_fill='#241516')
            yield 'WB'+str(7*j+v),orb
    yield 'WATCH_BUTTON',trim(pic('images/ui/charSelect/watcherButton.png')).resize((88,88),L)
    yield 'WATCH_PORTRAIT',ImageOps.fit(pic('images/ui/charSelect/watcherPortrait.jpg'),(400,240),L)
    # Keep the planted foot at x=44 in the original 104 x 80 frame.
    yield 'WATCH_IDLE',Image.open('build/rigs/69.png').convert('RGBA')
    for j,n in enumerate(('l1','l2','l3','l4','border')):
        yield 'ORB_W'+str(j),pic('images/ui/topPanel/purple/'+n+'.png').resize((64,64),L)
    for n,key in [('shoulder','REST_LIT3'),('shoulder2','REST_DARK3'),('corpse','FALLEN3')]:
        tex=fetch('characters/watcher/'+n+'.png')
        yield key,ImageOps.pad(trim(tex),(96,32),L,centering=(.5,1)) if n=='corpse' else ImageOps.fit(tex,(400,240),L).crop((0,76,180,240))
if __name__=='__main__':append_art(list(assets()))

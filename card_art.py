"""Compact faces shared by full and incremental resource builds."""
from pathlib import Path
from PIL import Image, ImageOps, ImageFont, ImageDraw, ImageFilter
from spine_source import root, pic, atlas
def font(sz):return ImageFont.truetype(str(root/'font/rus/FiraSansExtraCondensed-Bold.ttf'),sz)
sheet=atlas(Path('cardui'),'cardui')
def card_layer(name):return sheet['512/'+name]
def trim(im):return im.crop(im.getbbox())
# All portrait windows use a uniform source scale. Offsets are stored in
# source pixels per asset, including independent values for each hero.
import json
from functools import lru_cache
from io import BytesIO
from spine_source import jar
OFFSETS=json.loads(Path("portrait_offsets.json").read_text(encoding="utf8"))
@lru_cache(maxsize=8)
def compose_portrait(path,typ,name):
    im=Image.open(BytesIO(jar.read(path))).convert("RGBA")
    x0,y0,x1,y1=im.getbbox()
    # Cover only the actual mask. No mirroring, stretching or border fill.
    top,bottom={"attack":(94,421),"skill":(96,412),"power":(87,420)}[typ]
    mid=(top+bottom)/2
    dx,dy=OFFSETS[path.split("1024Portraits/")[1][:-4]]
    scale=max((bottom-top+3+2*abs(dy))/(y1-y0),273/(x1-x0))
    cx=max(x0+137/scale,min(x1-137/scale,(x0+x1)/2+dx))
    cy=(y0+y1)/2+dy/scale
    source=(1/scale,0,cx-169/scale,0,1/scale,cy-mid/scale)
    return im.transform((338,451),Image.Transform.AFFINE,source,Image.Resampling.BICUBIC)

def card_art(meta,color='red',plus=False,blank=False,*,portrait_only=False,custom=None):
    name=meta['asset']
    status=meta['type']=='STATUS'
    typ='skill' if status else meta['type'].lower()
    if status:color='gray'
    tier=meta['rarity'].lower()
    if tier not in ('rare','uncommon'):tier='common'
    card=trim(custom[0] if custom else card_layer('bg_'+typ+'_'+color)).resize((308,428),Image.Resampling.LANCZOS)
    card=ImageOps.expand(card,(15,17,15,6))
    path=('images/1024Portraits/curse/'+name+'.png' if name in ('injury','regret','decay','writhe','doubt','shame','parasite','pain','clumsy','normality','necronomicurse','ascenders_bane','curse_of_the_bell','pride') else 'images/1024Portraits/status/'+name+'.png' if status else 'images/1024Portraits/'+('colorless' if color=='gray' else color)+'/'+typ+'/'+name+'.png')
    geom={'attack':[(35,94),(302,94),(302,363),(169,421),(35,363)],'skill':[(35,96),(302,96),(302,412),(35,412)]}
    mask=Image.new('L',card.size)
    if typ=='power': ImageDraw.Draw(mask).ellipse((34,87,304,420),255)
    else: ImageDraw.Draw(mask).polygon(geom[typ],255)
    if custom:
        im=custom[1]
        scale=max(271/im.width,343/im.height)
        portrait=im.transform((338,451),Image.Transform.AFFINE,(1/scale,0,im.width/2-169/scale,0,1/scale,im.height/2-254/scale),Image.Resampling.BICUBIC)
    else:portrait=compose_portrait(path,typ,name)
    card.paste(portrait,mask=mask)
    # Trace the portrait mask to keep each silhouette without the desktop type tab.
    rim={'common':('#675e60','#d3cdcd'),'uncommon':('#367686','#88ecf3'),'rare':('#ad621a','#ffe38b')}[tier]
    pen=ImageDraw.Draw(card)
    for thickness,ink in [(16,rim[0]),(9,rim[1])]:
        if typ=='power':pen.ellipse((29,82,309,425),outline=ink,width=thickness)
        else:pen.line(geom[typ]+geom[typ][:1],ink,thickness,joint='curve')
    if portrait_only:
        # HOME has no hand UI. Centre the framed art before adding the title and cost layers.
        return card.crop((19,60,319,447))
    if custom and blank:return card
    label_layer(card,meta['name'],tier,plus,blank)
    d=ImageDraw.Draw(card)
    orb=trim(card_layer('card_'+('colorless' if color=='gray' else color)+'_orb'))
    card.alpha_composite(orb.resize((73,73),Image.Resampling.LANCZOS),(0,0))
    d.text((36,35),{-1:'X',-2:'–'}.get(meta['cost'],str(meta['cost'])),font=font(54),anchor='mm',fill='#fff8d8',stroke_width=5,stroke_fill='#371d20')
    return card


def label_layer(card,name,tier,plus=False,blank=False):
    label=' '.join(name.split()).rstrip('+')+('+' if plus else '')
    lines=[label]
    if ' ' in label and font(46).getlength(label)>223:
        ff=font(37)
        lines=min(([label[:i],label[i+1:]] for i,c in enumerate(label) if c==' '),
                  key=lambda a:max(ff.getlength(line) for line in a))
    double=len(lines)>1 and not blank
    # The lower half of the source image contains the two loose tails.
    # Centre the ink on the top band, leaving space for the orb on the left.
    banner=trim(card_layer('banner_'+tier))
    card.alpha_composite(banner.resize((338,182 if double else 139),Image.Resampling.LANCZOS),(0,27 if double else 35))
    sz=44 if double else 54
    while True:
        f=font(sz)
        masks=[]
        for line in lines:
            mask=Image.new('L',(800,80))
            pen=ImageDraw.Draw(mask)
            cursor=5
            for ch in line:
                pen.text((cursor,55),ch,font=f,anchor='ls',fill=255)
                cursor+=f.getlength(ch)+1
            masks.append(mask.crop(mask.getbbox()))
        height=sum(mask.height for mask in masks)+(9 if double else 0)
        if height<=(80 if double else 51) and masks[0].width<=(212 if double else 224) and masks[-1].width<=252:break
        sz-=1
        assert sz>12,label
    top=(83 if double else 77)-height//2
    title=Image.new('L',card.size)
    for j,mask in enumerate(masks):
        cx=max(169,(76 if double else 66)+mask.width//2) if j==0 else 169
        assert cx+mask.width//2<=297,label
        title.paste(mask,(cx-mask.width//2,top))
        top+=mask.height+9
    if blank:title=Image.new('L',card.size)
    card.paste('#20161d',(0,0,*card.size),title.filter(ImageFilter.MaxFilter(7)))
    card.paste('#a3ff57' if plus else '#fff9e7',(0,0,*card.size),title)
    return card

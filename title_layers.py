"""Prepare the two contiguous title views from the supplied scene atlas."""
from spine_source import atlas, Path, Image, pic
def title_views():
    layers=atlas(Path("title"),"title")
    scene=Image.new('RGBA',(1920,2280),'#6e9298')
    scene.alpha_composite(layers['jpg/sky'].resize((1920,1880),Image.Resampling.LANCZOS),(0,-306))
    scene.alpha_composite(layers['mg3Top'],(0,0))
    scene.alpha_composite(layers['mg3Bot'],(0,1139))
    for key in ['mg2','mg1','fg']:
        layer=layers[key]
        scene.alpha_composite(layer,(0,2280-layer.height))
    for j in (2,5,7,10,12):
        scene.alpha_composite(layers['midCloud'+str(j)],(0,320))
    for j in (1,3,6):
        scene.alpha_composite(layers['topCloud'+str(j)],(0,-180))
    top=scene.crop((0,0,1920,1140))
    bottom=scene.crop((200,1140,1720,2280))
    logo=pic('images/ui/title_logo/eng.png')
    return top,bottom,logo.crop(logo.getbbox()),layers['topCloud7'].crop((0,130,1920,1150))
if __name__=="__main__":
    for i,im in enumerate(title_views()):
        im.thumbnail((420,240))
        im.save('build/title%d.png'%i)

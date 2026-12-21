"""Slice the two contributed sprite sheets without stretching or replacing the art."""
import io, subprocess
from PIL import Image
from power_assets import append_art

def icons():
    for name,sheet,left,width in [('COIN',0,72,628),('DEVICE',0,706,710),('REST',1,1410,730)]:
        crop=f'crop={width}:724:{left}:0,scale=62:62:force_original_aspect_ratio=decrease:flags=lanczos,pad=64:64:(ow-iw)/2:(oh-ih)/2:color=black@0'
        raw=subprocess.check_output(['ffmpeg','-v','error','-i',f'assets/dim/icons{sheet}.png','-vf',crop,'-frames:v','1','-f','image2pipe','-vcodec','png','-'])
        yield 'DIM_'+name, Image.open(io.BytesIO(raw)).convert('RGBA')

if __name__=='__main__':append_art(icons())

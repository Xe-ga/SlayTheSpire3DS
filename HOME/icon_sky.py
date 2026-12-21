"""Pixel-art backdrop for the narrow exposed edges of the 48px HOME icon."""
import subprocess

# Warm grey woven paper. Quantize subtly to match the HOME RGB565 palette.
def pixel(x,y):
    x=min(x,47-x)
    tone=((x+2*y)%5==0)*5-((2*x+y)%7==0)*6
    return bytes(v+tone for v in (186,181,172))

def sky565(x,y,n):
    # The small SMDH slot is box-filtered from the 48-pixel source.
    k=48//n
    samples=[pixel(x*k+i,y*k+j) for i in range(k) for j in range(k)]
    r,g,b=(sum(c)//len(samples) for c in zip(*samples))
    return (r>>3)<<11 | (g>>2)<<5 | (b>>3)

def pack_icon(ffmpeg,src,out):
    sky=b''.join(pixel(x,y) for y in range(48) for x in range(48))
    # Composite at 8 samples per axis. Each pixel of the original 32x32
    # sprite occupies 11 samples. Threshold the stray alpha at the last corner.
    graph=("[0:v]scale=384:384:flags=neighbor,format=rgba[sky];"
           "[1:v]format=rgba,lut=a='if(gt(val,127),255,0)',scale=352:352:flags=neighbor[card];"
           "[sky][card]overlay=16:16:format=rgb,format=rgb24,scale=48:48:flags=area")
    subprocess.run([ffmpeg,'-v','error','-y','-f','rawvideo','-s','48x48','-pix_fmt','rgb24',
                    '-i','pipe:0','-i',src,'-filter_complex',graph,'-frames:v','1',out],input=sky,check=True)

import sys,subprocess,struct
from pathlib import Path
sys.path.insert(0,'.testlibs')
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_R0,UC_ARM_REG_PC

record='--demo' in sys.argv
tool='arm-none-eabi-'
elf='build/rig_test.elf'
subprocess.run([tool+'gcc',*(['-DRECORD_DEMO'] if record else []),'-O2','-marm','-march=armv6k','-mfloat-abi=soft','-nostartfiles',
    '-Wl,-Ttext=0x10000,-e,test','rig_test.c','-lm','--specs=nosys.specs','-o',elf],check=True)
subprocess.run([tool+'objcopy','-O','binary',elf,'build/rig_test.bin'],check=True)
addr=struct.unpack_from('<I',Path(elf).read_bytes(),24)[0]
cpu=Uc(UC_ARCH_ARM,UC_MODE_ARM)
cpu.mem_map(0x10000,0x2000000)
cpu.mem_write(0x10000,Path('build/rig_test.bin').read_bytes())
import numpy as np,zlib
from PIL import Image,ImageDraw
from motion import RIGS as ACTORS
def render(v,sheet):
    im=np.zeros((160,160,4),np.uint8)
    H,W=sheet.shape[:2]
    for tri in v.reshape(-1,3,8):
        xyz=tri[:,:2]
        xy=np.c_[xyz,np.ones(3)]
        if abs(np.linalg.det(xy))<.001:continue
        left,top=np.maximum(0,xyz.min(0).astype(int))
        right,bot=np.minimum(160,xyz.max(0).astype(int)+1)
        if right<=left or bot<=top:continue
        y,x=np.mgrid[top:bot,left:right]
        co=np.stack((x+.5,y+.5,np.ones_like(x)),axis=-1)@np.linalg.inv(xy)
        inside=co.min(-1)>=-1e-6
        x,y=x[inside],y[inside]
        uv=co[inside]@tri[:,3:5]
        src=sheet[np.clip(((1-uv[:,1])*H).astype(int),0,H-1),np.clip((uv[:,0]*W).astype(int),0,W-1)]
        tint=tri[0].view(np.uint8)[28:32]/255.
        a=src[:,3:]*tint[3]/255
        im[y,x,:3]=src[:,:3]*tint[:3]*a+im[y,x,:3]*(1-a)
        im[y,x,3]=np.maximum(src[:,3]*tint[3],im[y,x,3])
    return Image.fromarray(im)

data=Path('romfs/rig.bin').read_bytes()
assert data[:4]==b'RIG3' and struct.unpack_from('<I',data,4)[0]==len(ACTORS)
def chunk(i):
    pos,packed,size=struct.unpack_from('<III',data,8+i*12)
    assert packed<=524288 and size<=1048576
    raw=zlib.decompress(data[pos:pos+packed])
    assert len(raw)==size
    return raw
def simulate(key,t):
    cpu.mem_write(0x300000,struct.pack('<III',key,round(t*100),i))
    cpu.reg_write(UC_ARM_REG_SP,0x1f00000)
    cpu.reg_write(UC_ARM_REG_LR,0xff0000)
    cpu.emu_start(addr,0xff0000,count=50000000)
    assert cpu.reg_read(UC_ARM_REG_PC)==0xff0000 and cpu.reg_read(UC_ARM_REG_R0)==0
    n=struct.unpack('<I',cpu.mem_read(0x300000,4))[0]
    a=np.frombuffer(cpu.mem_read(0x400000,n*32),'<f4').reshape(-1,8)
    assert n and np.isfinite(a[:,:7]).all() and np.max(abs(a[:,:2]))<1500
    return a
cards=[]
for i,name in enumerate(ACTORS):
    blob=chunk(2*i)
    cpu.mem_write(0x200000,blob)
    W,H=struct.unpack_from('<II',blob,20)
    y,x=np.indices((H,W))
    idx=((y//8)*(W//8)+x//8)*64
    for k in range(3):idx+=((x>>k&1)+2*(y>>k&1))<<(2*k)
    sheet=np.frombuffer(chunk(2*i+1),np.uint8).reshape(-1,4)[idx][:,:,::-1]
    offsets=struct.unpack_from('<5I',blob,44)
    for key,off in enumerate(offsets):
        if not off:continue
        poses=[simulate(key,t) for t in (0,25,50,75,100)]
        if i==68 and not key:
            assert np.max(abs(poses[0][:,:2]-poses[1][:,:2]))>1
            if '--motion' in sys.argv:
                import subprocess
                with subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','160x160','-r','30','-i','pipe:0','-vf','scale=480:480:flags=lanczos','-pix_fmt','yuv420p','-movflags','+faststart','Polish0914-Idle.mp4'],stdin=subprocess.PIPE) as enc:
                    for t in range(150):
                        frame=render(simulate(0,t*2/3),sheet)
                        bg=Image.new('RGB',frame.size,'#1d2a32')
                        bg.paste(frame,(0,0),frame)
                        enc.stdin.write(bg.tobytes())
                assert not enc.returncode
        im=render(poses[2],sheet)
        assert im.getbbox(),(i,key)
        if not key and i>=45:
            im.crop(im.getbbox()).save(f"build/rigs/{i}.png")
            if '--export-layout' in sys.argv:
                # Positions and UVs for the small static preview, without pixels.
                Path(f'build/rigs/{i}.tri').write_bytes(poses[2].tobytes())
        cards.append((i,key,im))
        if not key and im.getbbox()[3]<136:print('contact',i,im.getbbox())
def gallery(cards,cols,path):
    demo=Image.new('RGB',(160*cols,178*((len(cards)+cols-1)//cols)),'#243744')
    draw=ImageDraw.Draw(demo)
    for j,(i,key,im) in enumerate(cards):
        x,y=j%cols*160,j//cols*178
        draw.line((x,y+144,x+159,y+144),fill='#476071')
        demo.paste(im,(x,y),im)
        draw.text((x+8,y+157),str(i)+' '+ACTORS[i]+' / '+str(key),fill='#ffdd98')
    demo.save(path)
gallery([c for c in cards if not c[1]],9,'build/rig-check.png')
gallery([c for c in cards if c[1]],9,'build/rig-actions.png')
print(len(ACTORS),'actors',len(cards),'clips, 5 ARM samples each')

gallery([c for c in cards if not c[1] and c[0]>=45],6,'build/rig14-models.png')

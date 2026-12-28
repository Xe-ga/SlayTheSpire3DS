"""Offline resource conversion inside an empty job directory."""
import os,sys,hashlib,shutil,subprocess,zipfile,struct,re,json,runpy
from pathlib import Path

BASE=Path(__file__).resolve().parent
sys.path.insert(0,str(BASE))
os.chdir(BASE)
TOOLS=Path(os.environ['STS3D_TOOLS'])
if os.name=='nt':
    os.environ['PATH']=str(TOOLS)+os.pathsep+os.environ['SystemRoot']+r'\System32'
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
for k in ('JAVA_TOOL_OPTIONS','_JAVA_OPTIONS','JDK_JAVA_OPTIONS','CLASSPATH'):
    os.environ.pop(k,None)

def tool(name):
    return TOOLS/(name+'.exe' if os.name=='nt' else name)

def status(p,key):
    print('@%d|%s'%(p,key),flush=True)

def convert_actor(i):
    import motion,spine_source
    motion.bake(spine_source.read,spine_source.spine,i)
    return i

def extract():
    with zipfile.ZipFile('../desktop-1.0.jar') as jar:
        for member in json.loads(Path('files.json').read_text()):
            jar.extract(member,'..')

def audio():
    from card_source import jar
    with open('romfs/sfx.bin','wb') as sound:
        from base_audio import sounds
        for cue in sounds:
            path=next(p for p in jar.namelist() if p.endswith(cue))
            pcm=subprocess.check_output(['ffmpeg','-v','error','-i','pipe:0','-t','1.2','-ar','22050','-ac','1','-f','s16le','pipe:1'],input=jar.read(path))
            sound.write(struct.pack('<I',len(pcm))+pcm)
    import selection_audio, audio27
    audio27.main()
    runpy.run_module('music_pack',run_name='__main__')

def banner():
    import numpy as np
    from PIL import Image
    from HOME import surfaces
    out=Path('HOME/Orbit')
    surfaces.atlas(out/'atlas.png',True)
    rgb=np.array(Image.open(out/'atlas.png'),dtype=np.uint16)[::-1]
    y,x=np.indices((256,256))
    idx=((y//8)*32+x//8)*64
    for k in range(3):idx+=((x>>k&1)+2*(y>>k&1))<<(2*k)
    tiled=np.zeros(65536,dtype='<u2')
    tiled[idx]=((rgb[:,:,0]>>4)<<12)|((rgb[:,:,1]>>4)<<8)|((rgb[:,:,2]>>4)<<4)|15
    geom=Path('HOME/geometry').read_bytes()
    (out/'Spire.cgfx').write_bytes(geom[:386688]+tiled.tobytes()+geom[386688:])
    with zipfile.ZipFile('../desktop-1.0.jar') as jar:
        sound=jar.read('audio/sound/SOTE_Logo_Echoing_ShortTail.ogg')
    subprocess.run(['ffmpeg','-v','error','-y','-i','pipe:0','-t','2.90','-af',
        'afade=t=in:st=0:d=0.006,afade=t=out:st=2.21:d=0.68,volume=2dB',
        '-ar','44100','-ac','2','-c:a','pcm_s16le',out/'Spire.wav'],input=sound,check=True)
    subprocess.run([tool('bannertool'),'makebanner','-ci',out/'Spire.cgfx','-a',out/'Spire.wav','-o',out/'Spire.bnr'],check=True)
    from HOME.verify import check_resources
    check_resources(out,require_alignment=True)

def shell(script,*args):
    subprocess.run([sys.executable,'-I','-X','utf8','-B','-u','pipeline.py',script,*args],check=True)

def convert():
    status(6,'unpack')
    extract()
    status(10,'models')
    shell('rig')
    import compiler_assets
    compiler_assets.render_icons()
    status(16,'poses')
    from concurrent.futures import ProcessPoolExecutor,as_completed
    from motion import ACTORS
    # Long rigs first. Worker count capped to keep peak memory predictable.
    order=sorted(range(len(ACTORS)),key=lambda n:-int(Path('build/rigs',f'{n}.json').stat().st_size))
    with ProcessPoolExecutor(max_workers=min(6,max(1,(os.cpu_count() or 2)-1))) as workers:
        jobs=[workers.submit(convert_actor,n) for n in order]
        for j,task in enumerate(as_completed(jobs)):
            task.result()
            status(16+int(42*(j+1)/len(order)),'poses')
    status(59,'art')
    shell('graphics')
    status(84,'audio')
    shell('audio')
    if os.environ.get("STS3D_FORMAT","cia")=="cia":
        status(91,'home')
        banner()
    package()

def package_homebrew():
    status(95,'homebrew')
    dest=Path('build/result.3dsx')
    icon=Path('HOME/Orbit/Spire.smdh')
    subprocess.run([TOOLS/'3dsxtool.exe','homebrew.elf',dest,
                    '--smdh='+str(icon),'--romfs=romfs'],check=True)
    status(98,'check')
    data=dest.read_bytes()
    assert data[:4]==b'3DSX' and struct.unpack_from('<H',data,4)[0]>=44
    offset,size,romfs=struct.unpack_from('<III',data,0x20)
    assert size==0x36c0 and 44<=offset and offset+size<=romfs<len(data)
    assert data[offset:offset+size]==icon.read_bytes()
    assert struct.unpack_from('<I',data,romfs)[0]==0x28
    for name in ('art.bin','rig.bin','sfx.bin'):
        assert (Path('romfs')/name).read_bytes() in data,name
    digest=hashlib.sha256(data).hexdigest()
    Path('build/result.sha256').write_text(digest,encoding='ascii')
    print('3DSX',len(data),digest,flush=True)

def package():
    if os.environ.get('STS3D_FORMAT')=='3dsx':
        return package_homebrew()
    status(95,'pack')
    from HOME.verify import check_launch,check_exefs
    home=Path('HOME/Orbit')
    dest=Path('build/result.cia')
    # The Linux installer stages the 1.0.3 builder's ELF and matching RSF.
    micro=int(re.search(r'(?m)^\s*RemasterVersion:\s*(\d+)',Path('StS3D.rsf').read_text())[1])
    assert micro in (3,4)
    subprocess.run([tool('makerom'),'-f','cia','-target','t','-o',dest,
        '-elf','port.elf','-icon',home/'Spire.smdh','-banner',home/'Spire.bnr','-rsf','StS3D.rsf',
        '-desc','app:4','-exefslogo','-major','1','-minor','0','-micro',str(micro)],check=True)
    status(98,'check')
    data=dest.read_bytes()
    h,_,_,a,b,c,_,n=struct.unpack_from('<IHHIIIIQ',data)
    off=sum((v+63)&~63 for v in (h,a,b,c))
    assert struct.unpack_from('>H',data,off-((c+63)&~63)+0x1dc)[0]==1024+micro
    rom=data[off:off+n]
    assert struct.unpack_from('<H',rom,0x20e)[0]==micro
    assert rom[0x100:0x104]==b'NCCH' and len(rom)==n
    assert int.from_bytes(rom[0x118:0x120],'little')==0x000400000F53D100
    check_launch(rom,check_exefs(rom,home))
    # Read the output back. Check payload membership as well as container offsets.
    files=[p for p in Path('romfs').rglob('*') if p.is_file()]
    assert len(files)==66
    for p in files:
        assert p.read_bytes() in rom,p
    digest=hashlib.sha256(data).hexdigest()
    Path('build/result.sha256').write_text(digest,encoding='ascii')
    print('CIA',len(data),digest,flush=True)

if __name__=='__main__':
    if not __debug__:raise RuntimeError('Validation is required')
    Path('romfs').mkdir(exist_ok=True)
    action=sys.argv[1]
    if action=='rig':import rig
    elif action=='graphics':
        sys.argv.append('--builder')
        import pack
    elif action=='audio':audio()
    elif action=='home':banner()
    elif action=='package':package()
    elif action=='convert':convert()
    else:raise ValueError(action)

"""Produce the public, self-contained Windows front end from the prepared 1.0.4 code."""
from prepare import ROOT,CODE,OUT,inputs,copy,os,sys,Path,struct,subprocess,zipfile
sys.path.insert(0,str(ROOT))
from runtime import build_runtime

def build():
    inputs()
    if '--reuse-runtime' not in sys.argv:build_runtime()
    copy(Path(os.environ['DEVKITPRO'])/'msys2/usr/share/licenses/m4/COPYING',CODE/'licenses/GPL-3.0.txt')
    (CODE/'licenses/Components.txt').write_text(
        'CPython https://www.python.org/\nNumPy https://numpy.org/\nPillow https://python-pillow.org/\n'
        'jawa https://github.com/TkTech/Jawa\n'
        'FFmpeg 9.0.2 via imageio-ffmpeg https://github.com/imageio/imageio-ffmpeg\n'
        'https://ffmpeg.org/releases/ffmpeg-9.0.2.tar.xz\n'
        'makerom 0.19.0 https://github.com/3DSGuy/Project_CTR\n'
        'bannertool https://github.com/Steveice10/bannertool\n',encoding='utf8')
    packed=OUT/'converter.zip'
    with zipfile.ZipFile(packed,'w',zipfile.ZIP_DEFLATED,compresslevel=4) as z:
        for d in ('recipe','licenses','runtime','3dsxtool.exe','makerom.exe','bannertool.exe','ffmpeg.exe'):
            p=CODE/d
            for f in sorted(p.rglob('*')) if p.is_dir() else [p]:
                if not f.is_file() or '__pycache__' in f.parts:continue
                assert f.suffix.lower() not in ('.jar','.cia','.3dsx','.bnr','.ima','.wav','.bin','.ogg','.pyc'),f
                name=('app/'+f.relative_to(p).as_posix()) if d=='recipe' else 'tools/'+f.relative_to(CODE).as_posix()
                z.write(f,name)
    icon=Path('HOME/Orbit/icon48.png').read_bytes()
    (OUT/'App.ico').write_bytes(struct.pack('<HHHBBBBHHII',0,1,1,48,48,0,0,1,32,len(icon),22)+icon)
    compile_shell()

def compile_shell():
    csc=Path(os.environ['SystemRoot'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
    result='StS3D-Builder-1.0.4.exe'
    subprocess.run([csc,'/nologo','/codepage:65001','/target:winexe','/platform:x64','/optimize+',
        '/r:System.IO.Compression.dll','/out:'+str(OUT/result),'/win32icon:'+str(OUT/'App.ico'),
        '/resource:'+str(OUT/'converter.zip')+',converter',str(ROOT/'Builder/Builder.cs')],check=True)
    (OUT/result).replace(ROOT/result)
    print('Builder:',result,Path(result).stat().st_size)
if __name__=='__main__':
    if '--shell-only' in sys.argv:compile_shell()
    else:build()

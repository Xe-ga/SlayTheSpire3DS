"""Assemble a private isolated runtime. No installer or registry changes."""
from prepare import CODE,copy,folder,Path,sys,zipfile
import sysconfig
def build_runtime():
    py=Path(sys.base_prefix)
    dest=CODE/'runtime'
    for name in ['python.exe','python3.dll','python315.dll','vcruntime140.dll','vcruntime140_1.dll']:
        copy(py/name,dest/name)
    copy(py/'LICENSE.txt',CODE/'licenses/Python.txt')
    for file in (py/'DLLs').iterdir():
        if file.suffix.lower() in ('.pyd','.dll') and not file.name.startswith(('tcl','_tk','_remote')):
            copy(file,dest/file.name)
    (dest/'python315._pth').write_text('stdlib.zip\n.\npackages\n',encoding='ascii')
    lib=py/'Lib'
    with zipfile.ZipFile(dest/'stdlib.zip','w',zipfile.ZIP_DEFLATED) as z:
        for p in lib.rglob('*.py'):
            rel=p.relative_to(lib)
            if rel.parts[0] in ('site-packages','test','idlelib','ensurepip','tkinter','venv','turtledemo','__pycache__'):continue
            z.write(p,rel.as_posix())
    packages=Path(sysconfig.get_path('purelib'))
    for name in ('numpy','numpy.libs','PIL'):
        folder(packages/name,dest/'packages'/name)
    for pattern in ('pillow-*','numpy-*','imageio_ffmpeg-*'):
        for info in packages.glob(pattern+'.dist-info'):
            for p in info.rglob('*'):
                if p.is_file() and ('licen' in str(p.relative_to(info)).lower() or p.name=='COPYING'):
                    copy(p,CODE/'licenses'/info.name/p.relative_to(info))
if __name__=='__main__':build_runtime()

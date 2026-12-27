"""Maintainer tool. Run from the project root. No game installation is copied."""
from pathlib import Path
import argparse, shutil, struct, subprocess, hashlib, json, os, re, sys, zipfile
ROOT=Path(__file__).resolve().parent.parent
os.chdir(ROOT)
OUT=ROOT/'build/forge'
CODE=OUT/'tools'
recipe=CODE/'recipe'
scripts="""artpack audio27 card_art card_source catalog credits_pack depth_layers dimensional_assets
dimensional_strings event_controls event_languages event_pack event_translations faces27 heart_assets
heart_strings items modes_art29 motion music_pack pack power_assets rig room_assets scene_pack
selection_audio spine_source title_layers ui_strings watcher_assets""".split()

def copy(src,dst):
    dst.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(src,dst)

def folder(src,dst):
    shutil.copytree(src,dst,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__','*.pyc','tests','test','*.pdb'))

def inputs():
    recipe.mkdir(parents=True,exist_ok=True)
    if not (CODE/'RigSampler.class').exists() or Path('RigSampler.java').stat().st_mtime>(CODE/'RigSampler.class').stat().st_mtime:
        subprocess.run(['javac','--release','8','-proc:none','-cp','../desktop-1.0.jar','-d',CODE,'RigSampler.java'],check=True)
    for f in scripts:copy(f+'.py',recipe/(f+'.py'))
    for n in ('ui-backdrop.png','portrait_offsets.json','ui_native.json','ui_en.json','StS3D.rsf'):
        copy(n,recipe/n)
    for name in ('port_ui','assets/dim'):folder(name,recipe/name)
    folder('.testlibs/jawa',recipe/'.testlibs/jawa')
    for name in ('jawa',):
        for p in Path('.testlibs').glob(name+'-*.dist-info/**/*LICEN*'):
            if p.is_file():copy(p,CODE/'licenses'/name/p.name)
    # The generators extract UI labels and spellings from these port sources.
    tables=['catalog.inc','data.c','items.inc','beyond_defs.inc','city_defs.inc']
    sources=__import__('ast').literal_eval(re.search(r'for f in (\(.+?\)):',Path('ui_strings.py').read_text(encoding='utf8'))[1])
    for name in set(sources).union(tables):
        copy(Path('source')/name,recipe/'source'/name)
    for f in ('compiler_assets.py','pipeline.py'):
        if Path('Builder',f).exists():copy('Builder/'+f,recipe/f)
    (recipe/'base_audio.py').write_text('sounds='+re.search(r'for name in (\[.UIHover[^\n]+\]):',Path('pack.py').read_text(encoding='utf8'))[1])
    copy('HOME/Orbit/motion.json',recipe/'HOME/Orbit/motion.json')
    for f in ('surfaces.py','verify.py','icon_sky.py'):copy('HOME/'+f,recipe/'HOME'/f)
    copy('HOME/Orbit/Spire.smdh',recipe/'HOME/Orbit/Spire.smdh')
    # Geometry with the image region removed. Reinsert from the user's atlas.
    cg=Path('HOME/Orbit/Spire.cgfx').read_bytes()
    assert len(cg)==518912
    (recipe/'HOME/geometry').write_bytes(cg[:386688]+cg[517760:])
    subprocess.run(['arm-none-eabi-strip','--strip-debug','StS3D-Update.elf','-o',recipe/'port.elf'],check=True)
    subprocess.run(['arm-none-eabi-strip','--strip-debug','StS3D-Homebrew.elf','-o',recipe/'homebrew.elf'],check=True)
    tool=Path(shutil.which('3dsxtool.exe')).resolve()
    copy(tool,CODE/'3dsxtool.exe')
    copy(tool.parents[2]/'licenses/3dstools/COPYING',CODE/'licenses/3dstools-COPYING.txt')
    copy('source/art_ids.h',recipe/'layout.h')
    first=int(Path('source/font_pages.h').read_text().split()[2])
    chars=list(map(int,Path('source/glyphs.h').read_text().split('{')[1].split('}')[0].split(',')))
    (recipe/'base_chars.json').write_text(json.dumps(chars[:first]))
    import artpack
    ar=Path('romfs/art.bin').read_bytes()
    count=artpack.HEADER.unpack_from(ar)[1]
    meta=[artpack.ENTRY.unpack_from(ar,16+i*16) for i in range(count)]
    (recipe/'textures.json').write_text(json.dumps([[w,h,n>>31] for off,n,w,h,W,H in meta]))
    # Reuse the same software rasterizer as the developer's ARM pose tests.
    test=Path('rig_test.py').read_text(encoding='utf8')
    render=test[test.index('def render('):test.index("data=Path('romfs/rig.bin')")]
    (recipe/'raster.py').write_text('import numpy as np\nfrom PIL import Image\n'+render)
    for i in range(45,70):copy(f'build/rigs/{i}.tri',recipe/f'build/rigs/{i}.tri')
    copy(CODE/'RigSampler.class',recipe/'build/rigs/RigSampler.class')
    # Lookup of files requiring filesystem access. Other inputs are read directly from the JAR.
    with zipfile.ZipFile('../desktop-1.0.jar') as z:
        paths=sorted(t.filename for t in z.infolist() if not t.is_dir() and
            (t.filename.startswith(('font/','localization/','images/1024Portraits/red/'))))
    (recipe/'files.json').write_text(json.dumps(paths))
    copy('../../../Tools/makerom/makerom.exe',CODE/'makerom.exe')
    copy('../../../Tools/bannertool/bannertool.exe',CODE/'bannertool.exe')
    copy('../../../Tools/bannertool/LICENSE.txt',CODE/'licenses/bannertool.txt')
    if not (CODE/'ffmpeg.exe').exists():
        import imageio_ffmpeg
        copy(imageio_ffmpeg.get_ffmpeg_exe(),CODE/'ffmpeg.exe')

if __name__=='__main__':
    sys.path.insert(0,str(ROOT))
    inputs()

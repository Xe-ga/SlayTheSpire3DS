"""Build a local CIA with the standard save profile and an optional HOME banner."""
from pathlib import Path
from shutil import which
import struct
import subprocess
import argparse
import os
import hashlib
import sys

def package(makerom, check, home=False, universal=False, classic=False, aligned=False, orbit=False):
    if not __debug__:
        raise RuntimeError('CIA validation requires Python without -O')
    stem = 'StS3D-Depth30' if check else 'StS3D-Polish0922'
    home=home or universal or classic or aligned or orbit
    if home:
        variant = 'Orbit' if orbit else 'Aligned' if aligned else 'Classic' if classic else 'Universal' if universal else ''
        suffix = '-' + variant if variant else ''
        name = Path(f'StS3D-1.0.2-HOME{suffix}.cia')
        folder = (Path('HOME')/variant).resolve()
        if not (aligned or orbit or classic):
            print('WARNING: experimental animated banner. HOME Menu freeze reported on hardware.', file=sys.stderr)
        icon_file = str(folder/'Spire.smdh')
        banner_args = ['-banner',str(folder/'Spire.bnr')]
        from HOME.verify import check_resources
        check_resources(folder,require_alignment=True)
    else:
        name = Path('build/cia-verify.cia' if check else 'StS3D-1.0.2.cia')
        icon_file = stem+'.smdh'
        banner_args = []
    temp = Path('build') / (name.stem + '.tmp.cia')
    subprocess.run([makerom, '-f','cia','-target','t','-o',str(temp),
                    '-elf',stem+'.elf','-icon',icon_file,*banner_args,'-rsf','StS3D.rsf',
                    '-desc','app:4','-exefslogo','-major','1','-minor','0','-micro','2'],check=True)
    data=temp.read_bytes()
    h,_,_,a,b,c,_,n=struct.unpack_from('<IHHIIIIQ',data)
    offset=sum((v+63)&~63 for v in (h,a,b,c))
    assert struct.unpack_from('>H',data,offset-((c+63)&~63)+0x1dc)[0]==1026, 'Expected version 1.0.2'
    rom=data[offset:offset+n]
    assert struct.unpack_from('<H',rom,0x20e)[0]==2
    assert rom[0x100:0x104]==b'NCCH' and len(rom)==n
    assert int.from_bytes(rom[0x118:0x120],'little')==0x000400000F53D100
    icon=Path(icon_file).read_bytes()
    assert icon.startswith(b'SMDH') and icon in rom
    if home:
        from HOME.verify import check_exefs,check_launch
        check_launch(rom,check_exefs(rom,folder))
    else:
        assert '1.0.2'.encode('utf-16le') in icon
    for table in Path('romfs/lang').glob('*.ui'):
        assert table.read_bytes() in rom,table
    if check:
        Path('build/cia-verify.cxi').write_bytes(rom)
    temp.replace(name)
    print(name,len(data),hashlib.sha256(data).hexdigest())

if __name__=='__main__':
    os.chdir(Path(__file__).resolve().parent)
    sys.path.insert(0, str(Path.cwd()))
    parser=argparse.ArgumentParser()
    variants=parser.add_mutually_exclusive_group()
    variants.add_argument('--classic',action='store_true',help='Use the stock static banner template')
    variants.add_argument('--aligned',action='store_true',help='Use the 128-byte aligned animated banner')
    variants.add_argument('--orbit',action='store_true',help='Use the larger counter-rotating banner')
    variants.add_argument('--home',action='store_true',help='Experimental animated banner, unsafe on hardware')
    variants.add_argument('--universal',action='store_true',help='Experimental animation, HOME freeze reported')
    variants.add_argument('--check',action='store_true',help='Package the automated diagnostic executable')
    parser.add_argument('--makerom',default=which('makerom') or '../../../Tools/makerom/makerom.exe')
    args=parser.parse_args()
    package(args.makerom,args.check,args.home,args.universal,args.classic,args.aligned,args.orbit)

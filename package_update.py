"""Package a code-only 3DS update.

First run python relic_lore.py [path/to/localization], then make RIG_LAB=1 UPDATE_ONLY=1.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess

BASE = 0x000400000F53D100
PATCH = 0x0004000E0F53D100
VERSION = (1, 0, 4)
VERSION_TEXT = '.'.join(map(str, VERSION))
NAME = f'StS3D-{VERSION_TEXT}-Update.cia'


def verify(path):
    data = path.read_bytes()
    h, _, _, cert, ticket, tmd, _, size = struct.unpack_from('<IHHIIIIQ', data)
    pos = sum((x + 63) & ~63 for x in (h, cert))
    assert int.from_bytes(data[pos+0x1dc:pos+0x1e4], 'big') == PATCH, 'ticket ID'
    pos += (ticket + 63) & ~63
    assert int.from_bytes(data[pos+0x18c:pos+0x194], 'big') == PATCH, 'TMD ID'
    assert struct.unpack_from('>HH', data, pos+0x1dc) == ((VERSION[0]<<10 | VERSION[1]<<4 | VERSION[2]), 1)
    off = pos + ((tmd + 63) & ~63)
    rom = data[off:off+size]
    assert len(rom) == size and rom[0x100:0x104] == b'NCCH'
    assert hashlib.sha256(rom).digest() == data[pos+0xb14:pos+0xb34]
    for field in (0x108, 0x118, 0x400, 0x800):
        expected = PATCH if field < 0x200 else BASE
        assert struct.unpack_from('<Q', rom, field)[0] == expected, hex(field)
    assert rom[0x20d] & 2 and rom[0x448] & 0x80 and rom[0x848] & 0x80
    assert struct.unpack_from('<H', rom, 0x20e)[0] == VERSION[2]
    assert hashlib.sha256(rom[0x200:0x600]).digest() == rom[0x160:0x180]
    assert not any(rom[0x1b0:0x1bc]), 'unexpected RomFS in code update'
    start, blocks, count = struct.unpack_from('<III', rom, 0x1a0)
    exe = rom[start*512:(start+blocks)*512]
    assert 0 < count <= blocks and len(exe) == blocks*512
    assert hashlib.sha256(exe[:count*512]).digest() == rom[0x1c0:0x1e0]
    files = {}
    for i in range(10):
        name, offset, length = struct.unpack_from('<8sII', exe, i*16)
        if not length:
            continue
        payload = exe[512+offset:512+offset+length]
        assert len(payload) == length
        assert hashlib.sha256(payload).digest() == exe[480-i*32:512-i*32]
        files[name.rstrip(b'\0')] = length
    assert set(files) == {b'.code', b'logo'} and files[b'logo'] == 8192
    print(f'{PATCH:016X} -> {BASE:016X}', len(data), hashlib.sha256(data).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--makerom', default=shutil.which('makerom') or 'build/bootstrap/tools/makerom.exe')
    parser.add_argument('--verify', type=Path, help='check an existing update without rebuilding')
    parser.add_argument('--output', type=Path, help='destination CIA path')
    args = parser.parse_args()
    if not __debug__:
        raise RuntimeError('Package checks require Python without -O')
    if args.verify:
        return verify(args.verify)
    os.chdir(Path(__file__).resolve().parent)
    elf = Path('StS3D-Update.elf')
    code = elf.read_bytes()
    assert f'3DS   {VERSION_TEXT}'.encode() in code
    assert f'StS3D {VERSION_TEXT} update ready'.encode() in code
    assert b'sdmc:/3ds/StS3D-Polish0922' in code
    rsf = Path('StS3D.rsf').read_text(encoding='utf8')
    # The update has its own remaster revision, separate from the base installer.
    rsf = rsf.replace("RemasterVersion: 3", f"RemasterVersion: {VERSION[2]}")
    assert f'RemasterVersion: {VERSION[2]}' in rsf
    # The base game supplies RomFS and the HOME Menu banner.
    for old, new in [('Category: Application', 'Category: Patch\n  TargetCategory: Application'),
                     ('RomFs:\n  RootPath: romfs\n', '')]:
        assert rsf.count(old) == 1, old
        rsf = rsf.replace(old, new)
    Path('build').mkdir(exist_ok=True)
    config = Path('build/update.rsf')
    config.write_text(rsf, encoding='utf8')
    tmp = Path('build') / NAME
    subprocess.run([args.makerom, '-f', 'cia', '-target', 't', '-o', tmp, '-elf', elf,
                    '-rsf', config, '-desc', 'app:4', '-exefslogo',
                    '-major', str(VERSION[0]), '-minor', str(VERSION[1]), '-micro', str(VERSION[2])],
                   check=True)
    verify(tmp)
    dest = args.output or Path(NAME)
    tmp.replace(dest)
    print(dest)


if __name__ == '__main__':
    main()

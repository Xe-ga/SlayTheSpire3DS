"""Check the exact local build and prepare an isolated Homebrew Launcher SD archive."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from struct import unpack_from
from zlib import crc32, decompress
import re

root = Path(__file__).resolve().parents[1]
app_path = root / 'StS3D-Hermit.3dsx'
app = app_path.read_bytes()
payload = (root / 'slot5/hermit.pack').read_bytes()
manifest = (root / 'source/hermit_manifest.h').read_text()
prefix = '3ds/StS3D-Hermit/'

assert app[:4] == b'3DSX' and 'StS 3DS - The Hermit'.encode('utf-16le') in app
for name in ('hermit.pack', 'options.bin', 'run.a', 'run.b', 'history.a', 'history.b'):
    assert ('sdmc:/' + prefix + name).encode() in app, name
for marker in (b'sdmc:/3ds/SlayTheSpire3DS/', b'sdmc:/3ds/StS3D-Polish0922/',
               b'sdmc:/3ds/StS3D-Depth30/', b'StS3D-Slot5/', b'slot5.done', b'slot5.log'):
    assert marker not in app, marker

def field(name):
    return int(re.search(r'#define HM_' + name + r' (0x[\da-f]+|\d+)', manifest)[1], 0)

n = field('N')
assert len(payload) == field('BYTES') and crc32(payload) == field('CRC')
assert unpack_from('<4sIII', payload) == (b'HMT1', n, len(payload), 1)
pos = 16 + n * 16 + 2 * 12
for i in range(n):
    off, size, w, h, W, H = unpack_from('<II4H', payload, 16 + i*16)
    assert off == pos and 0 < w <= W <= 1024 and 0 < h <= H <= 1024, i
    assert not W & (W - 1) and not H & (H - 1)
    pos += size
    assert len(decompress(payload[off:pos])) == W*H*4, i
for i in range(2):
    off, size, raw = unpack_from('<III', payload, 16 + n*16 + 12*i)
    assert off == pos and 0 < size <= 524288
    pos += size
    assert len(decompress(payload[off:pos])) == raw > 0
offsets = list(map(int, (root/'build/hermit_sfx.h').read_text().split('{')[1].split('}')[0].split(',')))
assert len(offsets) == 6 and offsets[0] == pos and offsets[-1] == len(payload)
for off, end in zip(offsets, offsets[1:]):
    size, = unpack_from('<I', payload, off)
    assert 0 < size <= 60000 and not size % 2 and off + 4 + size == end
extra = (root/'source/slot5_strings.h').read_text(encoding='utf8')
for en, ru in re.findall(r'uiLang\?"([^"]+)":"([^"]+)"', extra):
    assert re.findall('%[a-z]', ru) == re.findall('%[a-z]', en)
files = {prefix + app_path.name: app, prefix + 'hermit.pack': payload,
         'README_RU.md': (root/'slot5/README_RU.md').read_bytes()}
out = root.parent / 'Hermit-Lab-SD.zip'
tmp = out.with_suffix('.zip.part')
with ZipFile(tmp, 'w', ZIP_DEFLATED, compresslevel=2) as z:
    for file, data in files.items():
        z.writestr(file, data)
with ZipFile(tmp) as z:
    assert z.testzip() is None and set(z.namelist()) == set(files)
    for file, data in files.items():
        assert z.read(file) == data
tmp.replace(out)
print('Verified', n, 'textures, 2 rig entries, 5 sound effects, 3DSX', len(app), 'pack', len(payload))
print(out, out.stat().st_size)

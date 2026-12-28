# Credits and dependencies

**Game** — Slay the Spire by [Mega Crit](https://www.megacrit.com/). The game credits are available in the port. Players supply their own Windows or Linux Steam installation.

**3DS port** — PamfiT. Built using [devkitPro](https://devkitpro.org/), [libctru](https://github.com/devkitPro/libctru), [citro2d](https://github.com/devkitPro/citro2d), [citro3d](https://github.com/devkitPro/citro3d) and [zlib](https://zlib.net/).

## Linux installer 1.0.3

The [Linux installer](BUILDING.md#linux-installer) reads the conversion recipe, jawa and the 3DS program from the original 1.0.3 builder. It uses locally installed CPython, NumPy, Pillow, FFmpeg, makerom and bannertool. Remote installation uses [qrencode](https://fukuchi.org/works/qrencode/) for the terminal QR code and iproute2 for local address selection.

## Windows builder 1.0.3

| Component | Purpose |
| --- | --- |
| [CPython](https://www.python.org/), [NumPy](https://numpy.org/) and [Pillow](https://python-pillow.org/) | Runtime and image processing |
| [jawa](https://github.com/TkTech/Jawa) | Reading data from the local game archive |
| [FFmpeg 9.0.2](https://ffmpeg.org/releases/ffmpeg-9.0.2.tar.xz) via [imageio-ffmpeg](https://github.com/imageio/imageio-ffmpeg) | Local audio conversion |
| [makerom 0.19.0](https://github.com/3DSGuy/Project_CTR) | CIA packaging |
| [bannertool](https://github.com/Steveice10/bannertool) | HOME Menu banner and audio |

The builder embeds component notices under `tools/licenses/`. After [developer setup](BUILDING.md), these are available locally in `build/bootstrap/tools/licenses/`. Each component retains its own terms.

For a concern about a particular file or release, use the [rights-holder form](https://github.com/Xe-ga/SlayTheSpire3DS/issues/new?template=rights.yml). Please use public links and omit personal information.

The 1.0.4 Windows builder includes 3dsxtool from [devkitPro 3dstools 1.3.1](https://github.com/devkitPro/3dstools/tree/v1.3.1). Its license is bundled in the converter under tools/licenses/3dstools-COPYING.txt.

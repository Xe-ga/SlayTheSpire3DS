# Developer build

For a normal installation, use the [Windows builder](https://github.com/Xe-ga/SlayTheSpire3DS/releases/tag/v1.0.3) and follow the [player guide](README.md#build-and-install). This page is for people changing the 3DS code.

For the unchanged base CIA workflow, use the [1.0.3 build guide and checkout](https://github.com/Xe-ga/SlayTheSpire3DS/blob/v1.0.3/BUILDING.md). For 1.0.4 use the update target below. The separate 3DSX Hermit lab uses a different save directory.

## Prepare a local workspace

Use a fresh checkout on Windows x64, PowerShell 7, a supported Steam installation, and devkitPro with devkitARM, libctru, citro2d, citro3d, 3ds-zlib and the 3DS build tools. Choose a short checkout path without spaces. Keep several GB of free space.

1. Put the [original 1.0.1 builder](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.1/StS3D-Builder-1.0.1.exe) in the checkout root. Keep its filename unchanged. The setup script checks its SHA-256 before loading the embedded converter.
2. From the root, run the command below in PowerShell 7. Use the optional `-Game` parameter if Steam detection fails.

```powershell
.\Builder\Prepare-Source.ps1
# Alternatively, specify the game directory
# .\Builder\Prepare-Source.ps1 -Game 'D:\Steam\steamapps\common\SlayTheSpire'
```

This one-time step keeps the local Steam archive, extracted converter and temporary output in `build/bootstrap/`. It generates the missing text tables in `source/`, the assets in `romfs/` and the HOME Menu files in `HOME/Orbit/`. These paths are ignored by Git. The converter also builds an intermediate CIA with the release executable. **Use the package from the final step below to test your own code.**

The optional `-HeadersOnly` flag prepares just the C text tables for code checks. The script requires a clean staging directory on each run. Move an old `build/bootstrap/` aside before retrying. Keep game data and build outputs out of commits and reports.

## Update and optional DLC

In addition to the base text headers, this target needs locally generated Hermit definitions. In PowerShell set $env:DOWNFALL to the folder containing package/EvilWithin-modded.jar. From the checkout root, run the following with Python and Pillow installed.

    python slot5/pack.py

This writes the local definitions under build/ and the DLC data in slot5/hermit.pack. Keep these generated files out of Git. To package the optional DLC separately, run the following after preparing makerom or set the MAKEROM environment variable to its location.

    python slot5/package_dlc.py

The preparation step also generates `build/relic_lore.h` from the owner's local translations. Keep this generated header out of Git. To build the update for existing installations (upgrade tested from 1.0.3 in Azahar), compile the separate ELF in MSYS2.

```sh
make RIG_LAB=1 UPDATE_ONLY=1 -j4
```

From PowerShell, package and validate the update with the same local tools.

```powershell
.\build\bootstrap\tools\runtime\python.exe -I -X utf8 -B package_update.py
```

The 1.0.4 update is `StS3D-1.0.4-Update.cia`. The update uses the existing installation's banner and RomFS and keeps the same save directory.

The 1.0.4 release ships a separate cumulative update and optional DLC. The Windows builder is still the 1.0.3 version. Keep the lab 3DSX and its ELF out of the base game packaging process.

## Optional developer 3DSX

After preparing the local game assets and Hermit definitions, run the following from devkitPro MSYS2 at the checkout root.

    make RIG_LAB=1 -j4

This produces StS3D-Hermit.3dsx. The developer profile uses its own SD folder. See [the lab guide](slot5/README_RU.md).

## Source layout and checks

- [source/](source) and [modules/](modules) contain the C game code, rendering, text layout and persistence.
- [Builder/Builder.cs](Builder/Builder.cs) is the Windows UI. [Builder/pipeline.py](Builder/pipeline.py) converts local resources and validates the resulting package.
- [Builder/smoke.ps1](Builder/smoke.ps1) checks input errors and cancellation with the release EXE at the root. It uses temporary test fixtures.
- [Builder/audit.py](Builder/audit.py) compares a local CIA to a known-good build. Run `python Builder/audit.py new.cia reference.cia` with Python and NumPy available.
- [Builder/prepare.py](Builder/prepare.py), [Builder/runtime.py](Builder/runtime.py) and [Builder/release.py](Builder/release.py) are the maintainer scripts for preparing the Windows distribution. They assume a separate Windows toolchain, local banner project, generated rig data, port artwork and Python 3.15 environment. Those inputs are outside this source snapshot. The instructions above rebuild the 3DS application using the published converter.

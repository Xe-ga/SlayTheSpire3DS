# Developer build

For a normal installation, use the [Windows builder](https://github.com/Xe-ga/SlayTheSpire3DS/releases/latest) and follow the [player guide](README.md#build-and-install). This page is for people changing the 3DS code.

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

## Compile and package

Run the following in the devkitPro MSYS2 shell at the checkout root.

```sh
make RIG_LAB=1 -j4
```

The release configuration uses the internal target name `StS3D-Polish0922`. It outputs an ELF and a 3DSX. In PowerShell, package the newly compiled ELF using the local converter tools.

```powershell
.\build\bootstrap\tools\runtime\python.exe -I -X utf8 -B -u package_cia.py --orbit --makerom build/bootstrap/tools/makerom.exe
```

The result is `StS3D-1.0.3-HOME-Orbit.cia`. The packager checks the animated banner, icon and launch settings. To test another C change, repeat only compilation and packaging. This route uses the 1.0.1 resource layout. Changes to texture indices or resource formats also require updating the conversion recipe.

## Update and Windows builder

The preparation step also generates `build/relic_lore.h` from the owner's local translations. Keep this generated header out of Git. To build the update for users with 1.0.1 or 1.0.2 installed, compile the separate ELF in MSYS2.

```sh
make RIG_LAB=1 UPDATE_ONLY=1 -j4
```

From PowerShell, package and validate the update with the same local tools.

```powershell
.\build\bootstrap\tools\runtime\python.exe -I -X utf8 -B package_update.py
```

The output is `StS3D-1.0.3-Update.cia`. The update uses the existing installation's banner and RomFS and keeps the same save directory.

For a Windows distribution with this unchanged resource layout, run `.\Builder\Repack-Builder.ps1` after compiling the **full** release ELF. This needs Python on PATH, `arm-none-eabi-strip`, the .NET Framework x64 compiler and the verified 1.0.1 builder. It reuses the original conversion recipe and replaces just its ARM executable, packaging script and title settings. Test with `.\Builder\smoke.ps1` and run the resulting builder against a supported Steam installation.

## Source layout and checks

- [source/](source) and [modules/](modules) contain the C game code, rendering, text layout and persistence.
- [Builder/Builder.cs](Builder/Builder.cs) is the Windows UI. [Builder/pipeline.py](Builder/pipeline.py) converts local resources and validates the resulting package.
- [Builder/smoke.ps1](Builder/smoke.ps1) checks input errors and cancellation with the release EXE at the root. It uses temporary test fixtures.
- [Builder/audit.py](Builder/audit.py) compares a local CIA to a known-good build. Run `python Builder/audit.py new.cia reference.cia` with Python and NumPy available.
- [Builder/prepare.py](Builder/prepare.py), [Builder/runtime.py](Builder/runtime.py) and [Builder/release.py](Builder/release.py) are the maintainer scripts for preparing the Windows distribution. They assume a separate Windows toolchain, local banner project, generated rig data, port artwork and Python 3.15 environment. Those inputs are outside this source snapshot. The instructions above rebuild the 3DS application using the published converter.

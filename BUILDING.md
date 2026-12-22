# Build and install

For a first installation, use the [Linux installer](#linux-installer) or the [Windows builder](README.md#build-and-install). For changes to the 3DS code, follow the [Windows developer build](#windows-developer-build).

## Linux installer

Use Linux x86-64, Python 3.10 or newer, FFmpeg, [bannertool](https://github.com/Steveice10/bannertool), [makerom](https://github.com/3DSGuy/Project_CTR) and about 3 GB of free space. Put the native tools on `PATH` or pass `--makerom /path/to/makerom`. For QR installation, install `qrencode` and `iproute2`.

1. Install the first Slay the Spire from Steam with its bundled Linux Java runtime.
2. Save [StS3D-Builder-1.0.3.exe](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.3/StS3D-Builder-1.0.3.exe) in the checkout root or `~/Downloads`. The installer checks the SHA-256 and extracts the conversion recipe and compiled 3DS program. It never runs the EXE. To test changes to the C code, use the developer build below.
3. Set up a Python environment and start the installer from the checkout root.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install numpy 'Pillow>=9.1'
python Builder/linux.py
```

Conversion runs offline in a private temporary directory. To check your Steam files before building, run `python Builder/linux.py --check-game`. If detection fails, pass `--game PATH` for the game folder or JAR and `--builder PATH` for the downloaded builder.

The default output is `StS3D-1.0.3.cia` in the current directory. If the file already exists, the installer adds a number to the new filename. Choose a local filesystem supporting hard links with `--output DIR`.

### Install with FBI

Connect the 3DS and PC to the same trusted network. After verification, open **FBI → Remote Install → Scan QR Code**, scan the terminal code and confirm installation on the console. Keep the QR code private. Anyone on the network with that link can download the CIA over plain HTTP. The server stops after one download or ten minutes of waiting. Press Ctrl+C to stop it.

Use `--no-serve` for an offline SD card installation. To retry a transfer without rebuilding, run the following command with your saved filename.

```sh
python3 Builder/linux.py --serve-only StS3D-1.0.3.cia
```

If the default route uses a VPN, add `--bind 192.168.1.42` with your PC's LAN address. Use `--port 8080` to choose a fixed port. Keep all game data, generated files and QR codes out of commits and public reports.

Run `python3 Builder/test_linux.py` for offline tests with temporary fixtures.

## Windows developer build

### Prepare a local workspace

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

### Compile and package

Run the following in the devkitPro MSYS2 shell at the checkout root.

```sh
make RIG_LAB=1 -j4
```

The release configuration uses the internal target name `StS3D-Polish0922`. It outputs an ELF and a 3DSX. In PowerShell, package the newly compiled ELF using the local converter tools.

```powershell
.\build\bootstrap\tools\runtime\python.exe -I -X utf8 -B -u package_cia.py --orbit --makerom build/bootstrap/tools/makerom.exe
```

The result is `StS3D-1.0.3-HOME-Orbit.cia`. The packager checks the animated banner, icon and launch settings. To test another C change, repeat only compilation and packaging. This route uses the 1.0.1 resource layout. Changes to texture indices or resource formats also require updating the conversion recipe.

### Update and Windows builder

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

# Slay the Spire for Nintendo 3DS

[По-русски](README.ru.md) · [Releases](https://github.com/Xe-ga/SlayTheSpire3DS/releases) · [Report a bug](https://github.com/Xe-ga/SlayTheSpire3DS/issues/new?template=bug.yml)

An unofficial port by **PamfiT** for Old and New Nintendo 3DS and 2DS systems. Pick one of four characters, build a deck on the touch screen and watch the battle on the upper screen. The port supports stereoscopic 3D on compatible systems, Ascension up to level 20, Act IV, custom runs and offline daily challenges.

## Get 1.0.3

| Your setup | Download |
| --- | --- |
| Already playing 1.0.1 or 1.0.2 | [Update CIA](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.3/StS3D-1.0.3-Update.cia) · 835 KiB |
| First installation on Windows | [Windows x64 builder](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.3/StS3D-Builder-1.0.3.exe) |
| First installation on Linux | [Native Linux builder and QR install](BUILDING.md#linux-installer) |

**Updating from 1.0.1 or 1.0.2** — Close the game, back up `sdmc:/3ds/StS3D-Polish0922/` and copy the update CIA to the SD card. In **FBI → SD** choose the file and select **Install CIA**. Keep the base game installed. Open the same HOME Menu icon and check for **1.0.3** in the main menu. No PC rebuild is required.

**First installation** — On Windows, use the builder alone. The generated game already includes this update.

The builder converts your own [Steam installation of Slay the Spire](https://store.steampowered.com/app/646570/Slay_the_Spire/) into an installable CIA on your PC. It runs offline, leaves the Steam folder unchanged and never asks for Steam credentials. The builder has English and Russian interfaces. The game offers 25 language options.

## Install on Linux

Follow the [Linux setup guide](BUILDING.md#linux-installer) in this checkout. Save the 1.0.3 builder in `~/Downloads` and run `python Builder/linux.py` from the configured environment. The installer converts your Steam files offline using the resources inside the EXE.

On a trusted LAN, open **FBI → Remote Install → Scan QR Code** and scan the terminal code after verification. Keep the code and CIA private. For an offline installation, add `--no-serve` and copy the CIA to your SD card.

## What you need on Windows

- A Windows x64 PC with .NET Framework 4.8 and about 3 GB free for temporary files and output.
- The standard Windows Steam version of the first Slay the Spire, including its bundled Java runtime. Version 1.0.3 checks both files against the supported build.
- A 3DS or 2DS with custom firmware, an SD card and the FBI title installer.

## Build and install

1. Download **StS3D-Builder-1.0.3.exe** from [Releases](https://github.com/Xe-ga/SlayTheSpire3DS/releases/latest). The source archives are for developers.
2. Launch the builder. If detection fails, open **Steam → Library → Slay the Spire → Manage → Browse local files**. Drag the game folder or `desktop-1.0.jar` into the window.
3. Choose an output folder outside the Steam installation and click **Build CIA**. Leave the window open until verification finishes. Our test took about 14 minutes.
4. Click **Show in folder**. By default, the builder saves `StS3D-1.0.3.cia` to the desktop. If that name exists, the builder adds a number.
5. Copy the CIA to your SD card. On your console, open **FBI → SD**, select the file and choose **Install CIA**. Launch the game from the HOME Menu.

Keep your generated CIA and game files private. Only the builder is needed to make another copy from your own installation.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| Game not found | Choose the directory containing both `desktop-1.0.jar` and `jre/bin/java.exe`. |
| Unsupported game or Java version | Back up any mods, select the default Steam branch and verify installed files in Steam. A newer Steam build may need a builder update. |
| Not enough disk space | Allow 2,200 MiB on the temporary drive and 110 MiB at the destination. |
| Build failed | Open **Details** and [report the failing step](https://github.com/Xe-ga/SlayTheSpire3DS/issues/new?template=bug.yml). Redact personal paths first. |

For a console issue, include your model, game version, character and run seed if available. Back up the save folder `sdmc:/3ds/StS3D-Polish0922/` before changing installations.

## Source and credits

[Build from source](BUILDING.md) · [Builder code](Builder) · [Game code](source) · [Third-party components](THIRD_PARTY.md)

The repository contains the port and conversion code. The release includes the compiled ARM program and conversion tools. The builder prepares graphics, audio and language packs locally from Steam. The separate update contains the port executable with compiled text, including relic descriptions. It requires the base installation. Neither download includes a Steam JAR, a full game CIA or a complete RomFS.

**Rights holders** — Slay the Spire is a game by Mega Crit. This independent project is unaffiliated with Mega Crit and Nintendo. All names and trademarks belong to their respective owners. To request a review, correction or removal, [open a rights-holder report](https://github.com/Xe-ga/SlayTheSpire3DS/issues/new?template=rights.yml) with the relevant URL and a brief description. Issues are public. Please omit private contact details, identity documents and game files.

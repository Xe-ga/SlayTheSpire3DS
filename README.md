# Slay the Spire for Nintendo 3DS

[По-русски](README.ru.md) · [Releases](https://github.com/Xe-ga/SlayTheSpire3DS/releases) · [Report a bug](https://github.com/Xe-ga/SlayTheSpire3DS/issues/new?template=bug.yml)

An unofficial port by **PamfiT** for Old and New Nintendo 3DS and 2DS systems. Pick one of four base characters, build a deck on the touch screen and watch the battle on the upper screen. The port supports stereoscopic 3D on compatible systems, Ascension up to level 20, Act IV, custom runs and offline daily challenges.

## Install 1.0.4

[Downloads and QR codes for FBI](https://github.com/Xe-ga/SlayTheSpire3DS/releases/tag/v1.0.4)

1. **New install on Windows** — [Download Windows builder 1.0.4](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.4/StS3D-Builder-1.0.4.exe). Choose CIA for the HOME Menu or 3DSX for the Homebrew Launcher. Both include 1.0.4. On Linux, [build and install the 1.0.3 CIA](#install-on-linux), then follow step 2.
2. **Existing CIA 1.0.1–1.0.3** — Install the [cumulative update](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.4/StS3D-1.0.4-Update.cia). Close the game, back up `sdmc:/3ds/StS3D-Polish0922/` and keep the base game installed.
3. **Optional CIA DLC** — install [The Hermit DLC](https://github.com/Xe-ga/SlayTheSpire3DS/releases/download/v1.0.4/StS3D-The-Hermit-DLC.cia). Launch the same HOME Menu icon, check for 1.0.4 and choose Standard without entering a seed. The fifth character has 77 cards, separate unlocks and Ascension progress. DLC text is available in English and Russian and defaults to English for other languages.

Use **FBI → Remote Install → Scan QR Code** or copy the files to your SD card and select **FBI → SD → Install CIA**. All characters share one active run slot. Keep the DLC installed to resume a Hermit run.

Credit to the creators of The Hermit and the Downfall team.

The builder converts your own [Steam installation of Slay the Spire](https://store.steampowered.com/app/646570/Slay_the_Spire/) into a CIA or 3DSX on your PC. It runs offline, leaves the Steam folder unchanged and never asks for Steam credentials. The builder has English and Russian interfaces. The game offers 25 language options.

## Install on Linux

Follow the [Linux setup guide](BUILDING.md#linux-installer) in this checkout. Save the 1.0.3 builder in `~/Downloads` and run `python Builder/linux.py` from the configured environment. The installer converts your Steam files offline using the resources inside the EXE.

On a trusted LAN, open **FBI → Remote Install → Scan QR Code** and scan the terminal code after verification. Keep the code and CIA private. For an offline installation, add `--no-serve` and copy the CIA to your SD card.

## What you need on Windows

- A Windows x64 PC with .NET Framework 4.8 and about 3 GB free for temporary files and output.
- The standard Windows Steam version of the first Slay the Spire, including its bundled Java runtime. Version 1.0.4 checks both files against the supported build.
- A 3DS or 2DS with custom firmware, an SD card and either FBI (CIA) or the Homebrew Launcher (3DSX).

## Build and install

1. Download **StS3D-Builder-1.0.4.exe** from [Releases](https://github.com/Xe-ga/SlayTheSpire3DS/releases/tag/v1.0.4). The source archives are for developers.
2. Launch the builder. If detection fails, open **Steam → Library → Slay the Spire → Manage → Browse local files**. Drag the game folder or `desktop-1.0.jar` into the window.
3. Choose your format and an output folder outside Steam. Click **Build CIA** or **Build 3DSX**. After verification, click **Show in folder**.
4. **CIA** — copy the file to SD, install via **FBI → SD → Install CIA** and launch from the HOME Menu.
5. **3DSX** — copy the finished `.3dsx` file to `/3ds/` on SD and open it in the Homebrew Launcher. Rebuild and replace the file for later updates. The Update CIA only applies to the installed CIA version.

Keep your generated file and game files private. Only the builder is needed to make another copy from your own installation.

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

The repository contains the port and conversion code. The 1.0.4 builder includes the compiled ARM program and conversion tools. The builder prepares graphics, audio and language packs locally from Steam. The separate update contains the port executable with compiled text, including relic descriptions. It requires the base installation. The optional DLC supplies the character data. No download includes a Steam JAR, a full game CIA or a complete RomFS.

**Rights holders** — Slay the Spire is a game by Mega Crit. This independent project is unaffiliated with Mega Crit and Nintendo. All names and trademarks belong to their respective owners. To request a review, correction or removal, [open a rights-holder report](https://github.com/Xe-ga/SlayTheSpire3DS/issues/new?template=rights.yml) with the relevant URL and a brief description. Issues are public. Please omit private contact details, identity documents and game files.

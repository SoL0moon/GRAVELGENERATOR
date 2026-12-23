
<h1 align="center">GRAVELGENERATOR - NO ROCKS NEEDED - DRIVEABLE</h1>

<p align="center">
  <a href="https://github.com/SoL0moon/GRAVELGENERATOR/releases/download/v1.8.1/GRAVELGENERATOR-1.8.1-installer.zip"><img alt="Download with installer" height="48" src="https://img.shields.io/badge/DOWNLOAD-WITH%20INSTALLER%20(1.8.1)-1f6feb?style=for-the-badge"></a>
</p>

| Download | What it is |
|---|---|
| **[GRAVELGENERATOR 1.8.1 with installer](https://github.com/SoL0moon/GRAVELGENERATOR/releases/download/v1.8.1/GRAVELGENERATOR-1.8.1-installer.zip)** | both machines, a double-click installs them |
| [GRAVELGENERATOR 1.8.1 without installer](https://github.com/SoL0moon/GRAVELGENERATOR/releases/download/v1.8.1/GRAVELGENERATOR-1.8.1.zip) | the same files, you unpack them yourself |
| [GRAVELFEEDER TRAILER 1.0](https://github.com/SoL0moon/GRAVELGENERATOR/releases/download/trailer-v1.0/GRAVELFEEDER-TRAILER-1.0.zip) | extra: the small feeder as a trailer, needs GRAVELGENERATOR 1.8.0 and Open Dirt Mod Loader (not tested with 1.8.1) |
| [Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87) (Keem's loader) | needed for 1.8.1, on Nexus Mods |
| [GRAVELGENERATOR 1.8.0](https://github.com/SoL0moon/GRAVELGENERATOR/releases/tag/v1.8.0) | the version for [Open Dirt Mod Loader](https://www.nexusmods.com/dirttown/mods/583) |

<p align="center">Also on <a href="https://www.nexusmods.com/dirttown/mods/481">Nexus Mods</a>.</p>

<p align="center"><b>1.8.1 needs Keem's <a href="https://www.nexusmods.com/dirttown/mods/87">Dirt Town Mod Loader</a> 4.1.0 or newer. Install the loader first.<br>Using Open Dirt Mod Loader? Stay on <a href="https://github.com/SoL0moon/GRAVELGENERATOR/releases/tag/v1.8.0">1.8.0</a>.</b></p>

---

Two blue gravel machines for **Dirt Town** that make gravel out of nothing and load your trucks:

- **GRAVELFEEDER** – the rock crusher in blue
- **GRAVELFEEDER BIG** – a tracked machine with a round gravel silo and its own model. Real gravel falls from its belt, onto the ground and into your truck (drives like crap, but it drives)

Mostly drivable – put them wherever you want.

## Install

1. Install the **[Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87)** and close Dirt Town.
2. Back up your saves (`AppData\Roaming\Dirt Town`).
3. Download it **with installer** (button at the top) and unpack the whole zip.
4. Double-click **CLICK HERE TO INSTALL.bat**, read the notice, type YES. It checks for the loader, replaces an older version, copies the machines, sets `extended luau = true` and writes `install-log.txt`. It does not install a loader.
5. Start the game and buy GRAVELFEEDER or GRAVELFEEDER BIG at the forward station (VEHICLES).

Windows says "Windows protected your PC"? Click **More info > Run anyway**. Never played Dirt Town on this PC? Start it once to the main menu first.

**Without the installer:** use `GRAVELGENERATOR-1.8.1.zip` (Nexus Mods or Releases) and unpack it into the game folder,
then set `extended luau = true` in `mod_configs\mod_loader.ini`. Coming from an older version, first delete the folders `gravelfeeder` and `trackfeeder` in `%APPDATA%\Dirt Town\<number>\mods\`,
otherwise the old machines stay.

`extended luau` lets all mod scripts use more of the game, also scripts of a multiplayer host. Only use mods and join hosts you trust.

## Use

- Walk up to a machine: a card at the bottom centre shows its state.
- **Y** on, **X** off, **Alt+Y** mode (BED + GROUND / BEDS ONLY).
- **PageUp** 100 m³/min, **PageDown** 50 m³/min.
- Driving: **W** goes towards the belt, the belt is the front.
- Park the truck with its bed under the end of the belt. It is loaded only when the bed is really under it. A full truck is left alone; empty it and it is loaded again.
- GRAVELFEEDER BIG loads trucks at 25 m³/min so the gravel spreads better (`mulde` in `mod_configs\gravelfeeder.ini`, 5 to 100).
- Change keys in `mod_configs\gravelfeeder.ini`, they count in the game within a second.

## Multiplayer

- Every player needs the mod and the loader.
- The host's game runs the machines.
- 1.8.1 has not been tested in multiplayer yet.

## Needs

- Dirt Town 0.2.0 public, build **`8bc760ee0dcf`** (December 20 update). Truck loading and falling gravel work only on this
  build; on any other build they switch themselves off (the log says why) and only the plain ground pile works.
- [Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87) 4.1.0 or newer, with `extended luau = true`.

## Source

[`source/`](source) holds the source of `mods\gravelfeeder\gravelfeeder.dll` (card, keys, truck loading, falling gravel).
Build it with Visual Studio 2022 (C++ desktop tools): `source\build.bat` → `source\build\gravelfeeder.dll`,
or without Visual Studio: `source/build-zig.sh`.
See [`source/README.md`](source/README.md) for the game routines it uses. See [CHANGELOG.md](CHANGELOG.md) for changes.

## Credits

> When I wrote this code, only God and I knew how it worked. Now, only God knows.


- GRAVELGENERATOR / GRAVELFEEDER: **SoL0moon**
- The way truck loading calls the game comes from [Dirt Town Casual / Trainer Plus](https://github.com/nykez/DirtTownCasual)
  by nykez, MIT licence (`docs/LICENSE_TrainerPlus.txt` in the zip, `source/mod/docs/LICENSE_TrainerPlus.txt`).
- `source/sdk/opendirt.h`: plugin API of Open Dirt Mod Loader, MIT licence.
- `source/sdk/modloader.h`: plugin API of the [Dirt Town Mod Loader](https://github.com/veilednet/DirtTownModLoader) by veilednet, MIT licence (`source/sdk/LICENSE-modloader.txt`).

## Licence

GLWT (Good Luck With That), see [LICENSE.txt](LICENSE.txt). The parts from other projects keep their MIT licences (see Credits).

**Use at your own risk, no warranty, no liability. Back up your saves first.**

Made by **SoL0moon**.


<h1 align="center">GRAVELGENERATOR - NO ROCKS NEEDED - DRIVEABLE</h1>

<h2 align="center"><a href="https://www.nexusmods.com/dirttown/mods/481"><b>&gt;&gt;&gt; DOWNLOAD ON NEXUS MODS &lt;&lt;&lt;</b></a></h2>

<p align="center"><b>1.8.0 needs <a href="https://www.nexusmods.com/dirttown/mods/583">Open Dirt Mod Loader</a> 0.2.0 or newer. Install the loader first.</b></p>

---

Two blue gravel machines for **Dirt Town** that make gravel out of nothing and load your trucks:

- **GRAVELFEEDER** – the rock crusher in blue
- **GRAVELFEEDER BIG** – a tracked machine with a round gravel silo and its own model. Real gravel falls from its belt, onto the ground and into your truck (drives like crap, but it drives)

Mostly drivable – put them wherever you want.

## Install

1. Install **[Open Dirt Mod Loader](https://www.nexusmods.com/dirttown/mods/583)** and close Dirt Town.
2. Back up your saves (`AppData\Roaming\Dirt Town`).
3. Download **GRAVELGENERATOR-1.8.0-installer.zip** from [Releases](https://github.com/SoL0moon/GRAVELGENERATOR/releases/latest) and unpack the whole zip.
4. Double-click **CLICK HERE TO INSTALL.bat**, read the notice, type YES. It checks for the loader, replaces an older version, copies the machines and writes `install-log.txt`. It does not install a loader.
5. Start the game and buy GRAVELFEEDER or GRAVELFEEDER BIG at the forward station (VEHICLES).

Windows says "Windows protected your PC"? Click **More info > Run anyway**. Never played Dirt Town on this PC? Start it once to the main menu first.
**Without the installer:** use `GRAVELGENERATOR-1.8.0.zip` (Nexus Mods or Releases) and unpack it into the game folder.
Coming from 1.7.0 or older, first delete the folders `gravelfeeder` and `trackfeeder` in `%APPDATA%\Dirt Town\<number>\mods\`,
otherwise the old machines stay.

It does not work with the old Dirt Town Mod Loader.

## Use

- Walk up to a machine: a card at the bottom centre shows its state.
- **Y** on, **X** off, **Alt+Y** mode (BED + GROUND / BEDS ONLY).
- **PageUp** 100 m³/min, **PageDown** 50 m³/min.
- Park the truck with its bed under the end of the belt. It is loaded only when the bed is really under it. A full truck is left alone; empty it and it is loaded again.
- GRAVELFEEDER BIG loads trucks at 25 m³/min so the gravel spreads better (`mulde` in `mod_configs\gravelfeeder.ini`, 5 to 100).
- Change keys in `mod_configs\gravelfeeder.ini`, they count in the game within a second.

## Multiplayer

- Every player needs the mod and the loader.
- The host's game runs the machines. Only the host's keys work for now; keys for guests come with a later loader version.
- The falling gravel has not been tested in multiplayer yet.

## Needs

- Dirt Town 0.2.0 public, build **`8bc760ee0dcf`** (December 20 update). Truck loading and falling gravel work only on this
  build; on any other build they switch themselves off (the log says why) and only the plain ground pile works.
- [Open Dirt Mod Loader](https://www.nexusmods.com/dirttown/mods/583) 0.2.0 or newer.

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

## Licence

GLWT (Good Luck With That), see [LICENSE.txt](LICENSE.txt). The parts from other projects keep their MIT licences (see Credits).

**Use at your own risk, no warranty, no liability. Back up your saves first.**

Made by **SoL0moon**.

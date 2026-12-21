<h1 align="center">GRAVELGENERATOR - NO ROCKS NEEDED - DRIVEABLE</h1>

<h2 align="center"><a href="https://github.com/SoL0moon/GRAVELGENERATOR/releases/latest/download/GRAVELGENERATOR-1.6.0-installer.zip"><b>&gt;&gt;&gt; CLICK HERE TO DOWNLOAD THE EASY INSTALLER &lt;&lt;&lt;</b></a></h2>

<p align="center"><sub>(the download starts right away - unpack the zip, double-click <b>CLICK HERE TO INSTALL.bat</b>, type <b>YES</b>, done)</sub></p>

<p align="center"><b>The installer also sets up the Modloader Fix 1.0 for the Dec 20 game update - nothing else to download.</b></p>

---

Two blue gravel machines for **Dirt Town** that make gravel out of nothing and load your trucks:

- **GRAVELFEEDER** – the rock crusher in blue
- **GRAVELFEEDER BIG** – the big track feeder in blue (drives like crap, but it drives)

Mostly drivable – put them wherever you want.

## Install in 3 steps

1. Download **[GRAVELGENERATOR-1.6.0-installer.zip](https://github.com/SoL0moon/GRAVELGENERATOR/releases/latest/download/GRAVELGENERATOR-1.6.0-installer.zip)** and unpack it (right-click > Extract All).
2. Close Dirt Town, then double-click **CLICK HERE TO INSTALL.bat** and type YES.
3. Start the game and buy GRAVELFEEDER at the forward station (VEHICLES).

That's it – the installer also sets up the Modloader Fix 1.0 and turns on extended Luau. **Nothing else to download.**

Windows says "Windows protected your PC"? Click **More info > Run anyway**. Never played Dirt Town on this PC? Start it once to the main menu first.
Back up your saves first (`AppData\Roaming\Dirt Town`). 1.6.0 is for Dirt Town build `8bc760ee0dcf` (December 20 update).

## Manual install (advanced, without installer)

Only if you don't want the installer. The manual zip is on Nexus.

1. Install [Modloader Fix 1.0](https://github.com/SoL0moon/DIRT-TOWN-MODLOADER-FIX/releases/latest) and start the game once.
2. Close Dirt Town.
3. Unpack the zip **into the game folder** (the folder with `dirttown.exe`).
   Steam: right-click Dirt Town > Manage > Browse local files.
   You get `mods\gravelfeeder\`, `mods\gravelfeeder_machine\` and `mods\gravelfeeder_big_machine\`.
4. Open `<game>\mod_configs\mod_loader.ini` and set `extended luau = true`.
5. Start the game. The Mod Loader copies both machines into the game's mods folder by itself.

Updating from 1.5.0: unpack over the old files.

## Use

- Walk up to a machine: a card at the bottom centre shows its state.
- **Y** on, **X** off, **Alt+Y** mode (BED + GROUND / BEDS ONLY).
- **PageUp** 100 m³/min, **PageDown** 50 m³/min.
- **Alt+PageUp / Alt+PageDown**: loading zone bigger / smaller.
- Park the truck bed under the end of the belt. A full truck is left alone; empty it and it is loaded again.

## Multiplayer

- Every player needs the mod.
- The host's game runs the machines. Guests walk up and use the same keys – they are sent to the host.
- A guest can drive a feeder too, it keeps working.

## Needs

- Dirt Town 0.2.0 public, build **`8bc760ee0dcf`**. Truck loading works only on this build; on any other build it
  switches itself off (the log says why) and only the ground pile works.
- A Dirt Town Mod Loader that supports `8bc760ee0dcf`: for now the unofficial
  [Modloader Fix 1.0](https://github.com/SoL0moon/DIRT-TOWN-MODLOADER-FIX/releases/latest), later the
  [official loader](https://github.com/veilednet/DirtTownModLoader).

## Source

[`source/`](source) holds the source of `mods\gravelfeeder\gravelfeeder.dll` (card, keys, truck loading).
Build it with Visual Studio 2022 (C++ desktop tools): `source\build.bat` → `source\build\gravelfeeder.dll`.
See [`source/README.md`](source/README.md) for the game routines it uses. See [CHANGELOG.md](CHANGELOG.md) for changes.

## Credits

> When I wrote this code, only God and I knew how it worked. Now, only God knows.


- GRAVELGENERATOR / GRAVELFEEDER: **SoL0moon**
- The way truck loading calls the game comes from [Dirt Town Casual / Trainer Plus](https://github.com/nykez/DirtTownCasual)
  by nykez, MIT licence (`docs/LICENSE_TrainerPlus.txt` in the zip, `source/mod/docs/LICENSE_TrainerPlus.txt`).
- [Dirt Town Mod Loader](https://github.com/veilednet/DirtTownModLoader) by veilednet, MIT licence
  (`source/sdk/modloader.h`, `source/sdk/LICENSE-modloader.txt`); port to `8bc760ee0dcf` by Fabinext.

## Licence

GLWT (Good Luck With That), see [LICENSE.txt](LICENSE.txt). The parts from other projects keep their MIT licences (see Credits).

**Use at your own risk, no warranty, no liability. Back up your saves first.**

Made by **SoL0moon**.

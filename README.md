
<h1 align="center">GRAVELGENERATOR - NO ROCKS NEEDED - DRIVEABLE</h1>

<h2 align="center"><a href="https://www.nexusmods.com/dirttown/mods/481"><b>&gt;&gt;&gt; DOWNLOAD ON NEXUS MODS &lt;&lt;&lt;</b></a></h2>

<p align="center"><b>1.7.0 needs <a href="https://www.nexusmods.com/dirttown/mods/583">Open Dirt Mod Loader</a> 0.1.0 or newer. Install the loader first.</b></p>

---

Two blue gravel machines for **Dirt Town** that make gravel out of nothing and load your trucks:

- **GRAVELFEEDER** – the rock crusher in blue
- **GRAVELFEEDER BIG** – the big track feeder in blue (drives like crap, but it drives)

Mostly drivable – put them wherever you want.

## Install

1. Install **[Open Dirt Mod Loader](https://www.nexusmods.com/dirttown/mods/583)** and close Dirt Town.
2. Back up your saves (`AppData\Roaming\Dirt Town`).
3. Download **GRAVELGENERATOR 1.7.0** from [Nexus Mods](https://www.nexusmods.com/dirttown/mods/481) (or [Releases](https://github.com/SoL0moon/GRAVELGENERATOR/releases/latest)) and unpack the whole zip.
4. Double-click **CLICK HERE TO INSTALL.bat**, read the notice, type YES. It checks for the loader, copies the machines and writes `install-log.txt`. It does not install a loader.
5. Start the game and buy GRAVELFEEDER or GRAVELFEEDER BIG at the forward station (VEHICLES).

Windows says "Windows protected your PC"? Click **More info > Run anyway**. Never played Dirt Town on this PC? Start it once to the main menu first.
Installing by hand is explained in the `README.txt` inside the zip.

Updating from 1.6.0: install the loader, then run the 1.7.0 installer. 1.7.0 does not work with the old Dirt Town Mod Loader.

## Use

- Walk up to a machine: a card at the bottom centre shows its state.
- **Y** on, **X** off, **Alt+Y** mode (BED + GROUND / BEDS ONLY).
- **PageUp** 100 m³/min, **PageDown** 50 m³/min.
- **Alt+PageUp / Alt+PageDown**: loading zone bigger / smaller.
- Park the truck bed under the end of the belt. A full truck is left alone; empty it and it is loaded again.
- Change keys in `mod_configs\gravelfeeder.ini`, they count in the game within a second.

## Multiplayer

- Every player needs the mod and the loader.
- The host's game runs the machines. In 1.7.0 the host uses the keys; keys for guests come with a later loader version.

## Needs

- Dirt Town 0.2.0 public, build **`8bc760ee0dcf`** (December 20 update). Truck loading works only on this build; on any
  other build it switches itself off (the log says why) and only the ground pile works.
- [Open Dirt Mod Loader](https://www.nexusmods.com/dirttown/mods/583) 0.1.0 or newer.

## Source

[`source/`](source) holds the source of `mods\gravelfeeder\gravelfeeder.dll` (card, keys, truck loading).
Build it with Visual Studio 2022 (C++ desktop tools): `source\build.bat` → `source\build\gravelfeeder.dll`.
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

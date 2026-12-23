# gravelfeeder.dll (GRAVELGENERATOR controls)

Source of `mods\gravelfeeder\gravelfeeder.dll` for the GRAVELFEEDER and GRAVELFEEDER BIG machines in Dirt Town:
the card at the bottom centre, the keys (settings in `mod_configs\gravelfeeder.ini`), loading trucks parked under the belt, and the
real gravel that falls from the BIG's belt. The machine scripts (`gravelfeeder_step.luau`, `trackfeeder_step.luau`) decide when
gravel runs.

This is a rewrite for game build **8bc760ee0dcf** (0.2.0 public, Steam build 27535554). The 1.5.0 source was lost.
It is written against the API of **Open Dirt Mod Loader** (`sdk/opendirt.h`, `OdlPluginMain`). `src/keem_host.cpp` puts the same
API on top of the **Dirt Town Mod Loader** 4.1.0 or newer (`sdk/modloader.h`), which 1.8.1 is released for. On any other game build truck loading and falling gravel stay off.

## Build

```bat
build.bat
```

or without Visual Studio, with zig 0.13 (this is how the released DLLs were built; the MSVC build is untested):

```sh
./build-zig.sh
```

Output: `build\gravelfeeder.dll`. Copy it with `mod\mod.toml` to `<game>\mods\gravelfeeder\`. The log is `mods\modloader.log`
(Open Dirt: `mods\opendirt.log`).

## What it uses from the game (build 8bc760ee0dcf)

| What | Where |
|---|---|
| bed fill (site, machine, material, m3) | dirttown.exe+0x11FBA60 |
| tipper fill (site, tipper, material, m3) | +0x11FC190 |
| m3 aboard (load) | +0x3AE670 |
| machine position (out, machine) | vtable slot 30 |
| Machine's default bed info ("no bed") | +0x1BE6810, vtable slot +0x1D0 |
| site: machines {data, count} | +0x15760 |
| site: containers {data, count}, 0x340 each, load +0x108 | +0x16710 |
| site: materials (0x178 each), count | +0x31B8, +0x1DB28 |
| site: tippers (pointer to {data, count}) | +0x11DD0, tipper container +0x1674 |
| queue a loose grain (site+0x4AC8, pos, vel, material) | +0x13CEEE0 |
| ground height where grains live (site, x, z) | +0xD174B0 |
| loose grains: free places, queued | site+0x4AC8 +0x300, +0x318 |
| loose m3 per material | site+0x1DB50 |
| container: used, axes, position | +0, +0x20 / +0x30 / +0x40, +0x60 |
| container load: grid, cells, rim heights | +0x108, cells at +0x20, rims at +0x40 |

Every routine's first bytes and the instructions carrying these offsets are checked at start (`src/game8bc.cpp`);
if anything differs, truck loading stays off and the log says which.

## Licence

This source (everything except `sdk/`) is under the GLWT licence of the GRAVELGENERATOR repository (`LICENSE.txt`).
The parts taken from other projects keep their own MIT licences: see Credits.

## Credits

> When I wrote this code, only God and I knew how it worked. Now, only God knows.

- GRAVELGENERATOR / GRAVELFEEDER machines and scripts: SoL0moon.
- The way the game's bed fills are called comes from Dirt Town Casual (formerly Trainer Plus) by nykez, MIT licence
  (`mod/docs/LICENSE_TrainerPlus.txt`), https://github.com/nykez/DirtTownCasual
- `sdk/opendirt.h`: plugin API of Open Dirt Mod Loader by SoL0moon, MIT licence.
- `sdk/modloader.h`: Dirt Town Mod Loader by veilednet, MIT licence (`sdk/LICENSE-modloader.txt`).

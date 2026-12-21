# gravelfeeder.dll (GRAVELGENERATOR controls)

Source of `mods\gravelfeeder\gravelfeeder.dll` for the GRAVELFEEDER and GRAVELFEEDER BIG machines in Dirt Town:
the card at the bottom centre, the keys (mod.toml settings), and loading trucks parked under the belt. The machine
scripts (`gravelfeeder_step.luau`, `trackfeeder_step.luau`) pour the ground pile themselves.

This is a rewrite for game build **8bc760ee0dcf** (0.2.0 public, Steam build 27535554). The 1.5.0 source was lost.
It needs the Dirt Town Mod Loader with support for that build (until the official loader has it: the unofficial
[Modloader Fix 1.0](https://github.com/SoL0moon/DIRT-TOWN-MODLOADER-FIX/releases/latest)) and `extended luau = true`. On any other game build truck loading stays off.

## Build

```bat
build.bat
```

Output: `build\gravelfeeder.dll`. Copy it with `mod\mod.toml` to `<game>\mods\gravelfeeder\`.

## What it uses from the game (build 8bc760ee0dcf)

| What | Where |
|---|---|
| bed fill (site, machine, material, m3) | dirttown.exe+0x11FBA60 |
| tipper fill (site, tipper, material, m3) | +0x11FC190 |
| m3 aboard (load) | +0x3AE670 |
| machine position (out, machine) | vtable slot 30 (as the Mod Loader reads it on this build) |
| Machine's default bed info ("no bed") | +0x1BE6810, vtable slot +0x1D0 |
| site: machines {data, count} | +0x15760 |
| site: containers {data, count}, 0x340 each, load +0x108 | +0x16710 |
| site: materials (0x178 each), count | +0x31B8, +0x1DB28 |
| site: tippers (pointer to {data, count}) | +0x11DD0, tipper container +0x1674 |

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
- `sdk/modloader.h`: Dirt Town Mod Loader by veilednet, MIT licence (`sdk/LICENSE-modloader.txt`).

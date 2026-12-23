GRAVELGENERATOR 1.8.1 - GRAVELFEEDER and GRAVELFEEDER BIG
=========================================================
For the DIRT TOWN MOD LOADER (Keem's loader)

Two blue gravel machines that make gravel out of nothing and load your trucks:
- GRAVELFEEDER: the rock crusher in blue
- GRAVELFEEDER BIG: a tracked machine with a round gravel silo. Real gravel falls from its belt.

NEW IN 1.8.1
- Runs on the Dirt Town Mod Loader (Keem's loader) 4.1.0 or newer.
- W and S are swapped on both machines: W now drives towards the belt, so the belt is the front.
- Open Dirt Mod Loader users: keep using 1.8.0. A version of its own for that loader follows on its own page.

NEEDS
- Dirt Town 0.2.0 public, build 8bc760ee0dcf (the December 20 update).
- Dirt Town Mod Loader 4.1.0 or newer: https://www.nexusmods.com/dirttown/mods/87
- extended luau = true in mod_configs\mod_loader.ini
  It lets ALL mod scripts use more of the game, also scripts of a multiplayer host. Only use mods and join hosts you
  trust.

INSTALL
1. Install the Dirt Town Mod Loader, start the game once to the main menu and close it.
2. Back up your saves (AppData\Roaming\Dirt Town).
3. COMING FROM AN OLDER VERSION: delete the folders gravelfeeder and trackfeeder in
   %APPDATA%\Dirt Town\<number>\mods\
   The loader never overwrites folders it did not make, so the old machines would stay otherwise.
4. Unpack this zip into the game folder, the one with dirttown.exe (Steam: right-click Dirt Town > Manage > Browse
   local files). You get mods\gravelfeeder, mods\gravelfeeder_machine and mods\gravelfeeder_big_machine.
5. Open mod_configs\mod_loader.ini in the game folder with Notepad and set: extended luau = true
6. Start the game. The loader copies both machines into your profile. Buy them at the forward station (VEHICLES).

NOTHING HAPPENS AT THE MACHINE, NO CARD?
Check step 5, restart the game and look into mods\modloader.log.

BY HAND (if the loader does not copy them)
Copy mods\gravelfeeder_machine\official\gravelfeeder and mods\gravelfeeder_big_machine\official\trackfeeder
to %APPDATA%\Dirt Town\<number>\mods\

USE
- Walk up to a machine: a card at the bottom centre shows its state.
- Y on, X off, Alt+Y mode (BED + GROUND / BEDS ONLY).
- PageUp 100 m3 per minute, PageDown 50 m3 per minute (GRAVELFEEDER BIG loads trucks at 25, setting "mulde").
- Park the truck with its bed under the end of the belt. A full truck is left alone; empty it and it is loaded again.
- Keys: mod_configs\gravelfeeder.ini (changes count in the game within a second).

MULTIPLAYER
- Every player needs the mod and the loader. The host's game runs the machines.
- Not tested in multiplayer with this version yet.

UNINSTALL
Delete the three folders from step 4, and gravelfeeder and trackfeeder in %APPDATA%\Dirt Town\<number>\mods\.

Credits: the way truck loading calls the game comes from Dirt Town Casual / Trainer Plus
(nykez, MIT licence, docs\LICENSE_TrainerPlus.txt). The Dirt Town Mod Loader's plugin header is by veilednet
(MIT licence, docs\LICENSE_DirtTownModLoader.txt).
Use at your own risk, no warranty.
Made by SoL0moon.

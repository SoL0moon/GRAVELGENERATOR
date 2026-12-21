GRAVELGENERATOR 1.6.0 - GRAVELFEEDER and GRAVELFEEDER BIG
=========================================================

Two blue gravel machines that make gravel out of nothing and load your trucks:
- GRAVELFEEDER: the rock crusher in blue
- GRAVELFEEDER BIG: the big track feeder in blue

Install
1. Close Dirt Town.
2. Unpack this zip INTO THE GAME FOLDER (the folder with dirttown.exe).
   Steam: right-click Dirt Town > Manage > Browse local files.
   You get mods\gravelfeeder\, mods\gravelfeeder_machine\ and mods\gravelfeeder_big_machine\.
3. Open <game>\mod_configs\mod_loader.ini and set:  extended luau = true
4. Start the game. The Mod Loader copies both machines into the game's MODS folder by itself.
5. Buy GRAVELFEEDER or GRAVELFEEDER BIG at the forward station (VEHICLES).

Use
- Walk up to a machine: a card at the bottom centre shows its state.
- Y on, X off, Alt+Y mode (BED + GROUND / BEDS ONLY).
- PageUp 100 m3 per minute, PageDown 50 m3 per minute.
- Alt+PageUp / Alt+PageDown: loading zone bigger / smaller.
- Park the truck bed under the end of the belt. A truck that is full is left alone; empty it and it is loaded again.

Needs
- Dirt Town 0.2.0 public, build 8bc760ee0dcf (the December 20 update). Truck loading works ONLY on this build:
  on any other build it switches itself off (the log says why) and only the ground pile works.
- A Dirt Town Mod Loader that supports 8bc760ee0dcf. Until the official one does, use the unofficial
  Modloader Fix 1.0:
  https://github.com/SoL0moon/DIRT-TOWN-MODLOADER-FIX/releases/latest
  Install it first and start the game once.

Multiplayer
- Every player needs the mod (the files next to dirttown.exe are not sent by the host).
- The host's game runs the machines (only the host may change the ground and load trucks). Guests walk up and
  use the same keys: they are sent to the host. A guest may also drive a feeder - it keeps working.

Credits: the way truck loading calls the game comes from Dirt Town Casual / Trainer Plus
(nykez, MIT licence, docs\LICENSE_TrainerPlus.txt).
Use at your own risk, no warranty. Back up your saves first (AppData\Roaming\Dirt Town).
Made by SoL0moon.

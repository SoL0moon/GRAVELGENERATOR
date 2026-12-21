GRAVELGENERATOR 1.7.0 - GRAVELFEEDER and GRAVELFEEDER BIG
=========================================================

Two blue gravel machines that make gravel out of nothing and load your trucks:
- GRAVELFEEDER: the rock crusher in blue
- GRAVELFEEDER BIG: the big track feeder in blue

NEEDS
- Dirt Town 0.2.0 public, build 8bc760ee0dcf (the December 20 update).
- Open Dirt Mod Loader 0.1.0 or newer (Nexus Mods, Dirt Town). Install it first: its version.dll goes next to dirttown.exe.
  1.7.0 does not work with the old Dirt Town Mod Loader or the Modloader Fix.

EASY INSTALL (Windows)
1. Install Open Dirt Mod Loader and close Dirt Town.
2. SAVE UR DATA: back up AppData\Roaming\Dirt Town (your saves).
3. Unpack the WHOLE zip (right-click > Extract All). Do not run it from inside the zip.
4. Double-click "CLICK HERE TO INSTALL.bat", read the notice, type YES.
   It finds the game, checks the loader, copies everything and writes install-log.txt. Errors are shown in red.
5. Start the game and buy GRAVELFEEDER or GRAVELFEEDER BIG at the forward station (VEHICLES).

Windows may warn about the .bat ("Windows protected your PC"): More info > Run anyway.

BY HAND
- files\game\mods\gravelfeeder  ->  <game folder>\mods\gravelfeeder
- files\appdata\gravelfeeder and files\appdata\trackfeeder  ->  %APPDATA%\Dirt Town\<number>\mods\
- Delete <game folder>\mods\gravelfeeder_machine and mods\gravelfeeder_big_machine if an older version left them.

USE
- Walk up to a machine: a card at the bottom centre shows its state.
- Y on, X off, Alt+Y mode (BED + GROUND / BEDS ONLY).
- PageUp 100 m3 per minute, PageDown 50 m3 per minute.
- Alt+PageUp / Alt+PageDown: loading zone bigger / smaller.
- Park the truck bed under the end of the belt. A full truck is left alone; empty it and it is loaded again.
- Keys: mod_configs\gravelfeeder.ini (changes count in the game within a second).

MULTIPLAYER
- Every player needs the mod and the loader. The host's game runs the machines (only the host changes the ground
  and loads trucks). In 1.7.0 the host uses the keys; keys of guests come with a later loader version.

Credits: the way truck loading calls the game comes from Dirt Town Casual / Trainer Plus
(nykez, MIT licence, files\game\mods\gravelfeeder\docs\LICENSE_TrainerPlus.txt).
Use at your own risk, no warranty. Back up your saves first (AppData\Roaming\Dirt Town).
Made by SoL0moon.

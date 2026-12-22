GRAVELGENERATOR 1.8.0 - GRAVELFEEDER and GRAVELFEEDER BIG
=========================================================

Two blue gravel machines that make gravel out of nothing and load your trucks:
- GRAVELFEEDER: the rock crusher in blue
- GRAVELFEEDER BIG: a tracked machine with a round gravel silo, its own model since 1.8.0

NEW IN 1.8.0
- GRAVELFEEDER BIG has a new model, and real gravel falls from its belt: onto the ground and into the truck bed.
  When the heap in the bed gets high, the rest is laid in directly.
  While it loads a truck it slows down to 25 m3 per minute, so the gravel spreads better
  (setting "mulde" in mod_configs\gravelfeeder.ini, 5 to 100).
- Both machines load a truck only when its bed is really under the end of the belt.
- The loading zone keys (Alt+PageUp / Alt+PageDown) are gone. They are not needed any more.

NEEDS
- Dirt Town 0.2.0 public, build 8bc760ee0dcf (the December 20 update).
- Open Dirt Mod Loader 0.2.0 or newer: https://www.nexusmods.com/dirttown/mods/583
  It does not work with the old Dirt Town Mod Loader or the Modloader Fix.

EASY INSTALL (Windows)
1. Install Open Dirt Mod Loader and close Dirt Town.
2. SAVE UR DATA: back up AppData\Roaming\Dirt Town (your saves).
3. Unpack the WHOLE zip (right-click > Extract All). Do not run it from inside the zip.
4. Double-click "CLICK HERE TO INSTALL.bat", read the notice, type YES.
   It finds the game, checks the loader, replaces an older GRAVELGENERATOR and writes install-log.txt.
   Errors are shown in red.
5. Start the game and buy GRAVELFEEDER or GRAVELFEEDER BIG at the forward station (VEHICLES).

Windows may warn about the .bat ("Windows protected your PC"): More info > Run anyway.

BY HAND
- Delete the folders gravelfeeder and trackfeeder in %APPDATA%\Dirt Town\<number>\mods\ and, in the game folder,
  mods\gravelfeeder_machine and mods\gravelfeeder_big_machine if an older version left them.
- files\game\mods\gravelfeeder  ->  <game folder>\mods\gravelfeeder
- files\appdata\gravelfeeder and files\appdata\trackfeeder  ->  %APPDATA%\Dirt Town\<number>\mods\

USE
- Walk up to a machine: a card at the bottom centre shows its state.
- Y on, X off, Alt+Y mode (BED + GROUND / BEDS ONLY).
- PageUp 100 m3 per minute, PageDown 50 m3 per minute (GRAVELFEEDER BIG loads trucks at 25).
- Park the truck with its bed under the end of the belt. A full truck is left alone; empty it and it is loaded again.
- Keys: mod_configs\gravelfeeder.ini (changes count in the game within a second).

MULTIPLAYER
- Every player needs the mod and the loader. The host's game runs the machines, and only the host's keys work for now.
- The falling gravel has not been tested in multiplayer yet.

UNINSTALL
Delete mods\gravelfeeder in the game folder, and gravelfeeder and trackfeeder in %APPDATA%\Dirt Town\<number>\mods\.

Credits: the way truck loading calls the game comes from Dirt Town Casual / Trainer Plus
(nykez, MIT licence, files\game\mods\gravelfeeder\docs\LICENSE_TrainerPlus.txt).
Use at your own risk, no warranty.
Made by SoL0moon.

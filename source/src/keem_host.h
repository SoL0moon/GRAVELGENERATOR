// Runs the plugin on the Dirt Town Mod Loader (keemm4 / veilednet, 4.1.0 or newer) as well: its API (sdk/modloader.h)
// behind the same table Open Dirt Mod Loader hands in.
#pragma once
#include "opendirt.h"

// The table, or null when the game does not run on the Dirt Town Mod Loader (Open Dirt Mod Loader offers the same old
// API for old mods, but calls OdlPluginMain itself). Safe to call from DllMain.
const OdlHost* KeemHost();
// "extended luau" is off in mod_configs\mod_loader.ini: say so in the log and on screen
void KeemSayLuauOff();

# Changelog

## 1.8.1
- **Runs on Keem's Dirt Town Mod Loader** 4.1.0 or newer. Needs `extended luau = true` in `mod_configs\mod_loader.ini`; the
  installer sets it, and the game shows a note when it is off.
- **W and S are swapped on both machines**: W now drives towards the belt, so the belt is the front.
- Open Dirt Mod Loader users stay on 1.8.0.

## 1.8.0
- **GRAVELFEEDER BIG has a new model of its own**: a tracked machine with a round gravel silo. Its id stays `trackfeeder`.
- **Real gravel falls from its belt**, onto the ground and into the truck bed. When the heap in the bed gets high, the
  rest is laid in with the game's own fill.
- **Both machines load only when the truck's bed is really under the end of the belt.** The loading zone setting and its
  keys (Alt+PageUp / Alt+PageDown) are gone. A tilted bed is not loaded.
- GRAVELFEEDER BIG loads trucks at 25 m³/min at most (setting `mulde` in `mod_configs\gravelfeeder.ini`, 5 to 100).
- The card counts loose gravel in the bed at once.
- Needs Open Dirt Mod Loader 0.2.0 or newer.

## 1.7.0
- **Runs on Open Dirt Mod Loader** 0.1.0 or newer (Nexus Mods). The Modloader Fix is no longer bundled or
  installed, and `extended luau` is not needed.
- `gravelfeeder.dll` uses the Open Dirt API (`sdk/opendirt.h`). Its settings are declared by the DLL itself
  (`mod_configs\gravelfeeder.ini`), `mod.toml` is gone.
- Multiplayer: guests' keys are not sent to the host yet (comes with a later loader version).

## 1.6.0
- **Dirt Town build 8bc760ee0dcf** (0.2.0 public, December 20 update) is supported again.
- **Truck loading rewritten** (new `gravelfeeder.dll`, source included): finds the truck bed under the belt through
  the game's own routines and fills it with gravel at the set rate. A full bed is left alone until it is emptied.
- Truck loading works only on build 8bc760ee0dcf. On other builds it switches itself off and the ground pile still works.
- **Needs a Mod Loader that supports 8bc760ee0dcf**: until the official loader does, use the unofficial
  Modloader Fix 1.0. The GitHub installer installs it for you.
- The Alt+D debug overlay of earlier versions is not included any more.

## 1.5.0
- **Multiplayer:** the host's game now runs both feeders. Guests walk up and use the same keys (sent to the host).
- A guest can drive a feeder and it keeps pouring and loading trucks.
- On/off is kept when the driver changes.

## 1.4.0
- GRAVELFEEDER and GRAVELFEEDER BIG in one download.

## 1.3.3
- Fix: "no tune entry 'head_z'" error.

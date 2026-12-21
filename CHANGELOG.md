# Changelog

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

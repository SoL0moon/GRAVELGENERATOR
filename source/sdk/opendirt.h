// Open Dirt Mod Loader plugin API (version 1).
//
// A plugin is a DLL in a folder under <game>\mods\ that exports
//
//     extern "C" __declspec(dllexport) int OdlPluginMain(const OdlHost* host);
//
// The loader calls it once at start (on a worker thread, before any site is loaded). Return 1 when the plugin is
// ready, 0 to be unloaded again. Keep the host pointer: it stays valid while the game runs.
//
// Everything is plain C so any compiler can use it. Callbacks run on the game's main thread; keep them short. The
// loader guards every callback (a plugin that faults three times is switched off) but catch your own faults too.
#pragma once
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ODL_API_VERSION 1

// A card at the bottom centre of the screen: what is in reach and its keys. Hand one in every frame or tick it
// should show; it fades a moment after the last one.
typedef struct OdlCard {
    const char* title;          // "GRAVELFEEDER"
    const char* state;          // a line under the title: "ON - loading a truck"
    int keys;                   // 0..3
    const char* key[3];         // key chips: "Y" (OdlHost.key_label gives a setting's chip)
    const char* what[3];        // what each key does: "Switch off"
    const char* hint;           // a small line at the bottom, or NULL
} OdlCard;

// The game's own Luau C API (same meaning as Luau's lua.h / lualib.h; L is a lua_State*). Raise errors with
// error() as the very last thing a function does, with no C++ objects alive in it.
#define ODL_LUA_GLOBALSINDEX (-10002)
enum { ODL_TNIL = 0, ODL_TBOOLEAN = 1, ODL_TLIGHTUSERDATA = 2, ODL_TNUMBER = 3, ODL_TVECTOR = 4, ODL_TSTRING = 5, ODL_TTABLE = 6 };
typedef int (*OdlLuaFn)(void* L);
typedef struct OdlLua {
    int (*gettop)(void* L);
    void (*settop)(void* L, int idx);
    int (*type)(void* L, int idx);
    const char* (*typename_)(void* L, int t);
    void (*pushvalue)(void* L, int idx);
    void (*pushnil)(void* L);
    void (*pushnumber)(void* L, double n);
    void (*pushinteger)(void* L, int n);
    void (*pushboolean)(void* L, int b);
    void (*pushstring)(void* L, const char* s);
    void (*pushlstring)(void* L, const char* s, size_t len);
    void (*pushvector)(void* L, float x, float y, float z);
    void (*pushcclosurek)(void* L, OdlLuaFn fn, const char* debugname, int nup, void* cont);
    void (*createtable)(void* L, int narr, int nrec);
    void (*getfield)(void* L, int idx, const char* k);
    void (*setfield)(void* L, int idx, const char* k);
    void (*rawget)(void* L, int idx);
    void (*rawset)(void* L, int idx);
    int (*toboolean)(void* L, int idx);
    double (*checknumber)(void* L, int arg);
    int (*checkinteger)(void* L, int arg);
    const char* (*checklstring)(void* L, int arg, size_t* len);
    void (*checktype)(void* L, int arg, int t);
    void (*checkany)(void* L, int arg);
    const char* (*tolstring)(void* L, int idx, size_t* len);
    int (*error)(void* L, const char* fmt, ...);
} OdlLua;

typedef void (*OdlSiteFn)(uintptr_t site);

typedef struct OdlHost {
    int version;                    // ODL_API_VERSION of this table
    const char* loader_version;     // "0.1.0"
    const char* game_id;            // the game's build id, as its main menu shows it: "8bc760ee0dcf"
    uint8_t* game;                  // dirttown.exe in memory (its base address)

    // mods\opendirt.log: "<mod>: <text>"
    void (*log)(const char* mod, const char* fmt, ...);

    // be called once per simulation step (main thread), or once per frame inside the game's Dear ImGui frame
    int (*on_tick)(const char* mod, OdlSiteFn fn);
    int (*on_frame)(const char* mod, OdlSiteFn fn);

    // settings in mod_configs\<mod>.ini. declare_setting adds a missing line (with its help as a comment) so players
    // can see and change it. Key texts: "F10", "Alt+I", "PageUp", "Up or O", "none".
    void (*declare_setting)(const char* mod, const char* name, const char* default_value, const char* help);
    int (*setting)(const char* mod, const char* name, char* out, int n);     // the value, length; 0 when unset
    int (*set_setting)(const char* mod, const char* name, const char* value);
    int (*key_held)(const char* mod, const char* name);                       // down now (game window in front)
    int (*key_pressed)(const char* mod, const char* name);                    // went down since this mod last asked
    int (*key_label)(const char* mod, const char* name, char* out, int n);    // as a chip: "PgUp"; "" when off

    // the HUD
    void (*card)(const OdlCard* card);
    void (*toast)(const char* text);

    // the site (0 when none is loaded)
    uintptr_t (*site)(void);
    int (*machine_count)(uintptr_t site);
    uintptr_t (*machine)(uintptr_t site, int index);
    int (*machine_name)(uintptr_t machine, char* out, int n);
    int (*machine_pos)(uintptr_t machine, double xyz[3]);
    int (*player_pos)(uintptr_t site, double xyz[3]);     // where the local player is (seated: the machine's place)
    // multiplayer: 1 in single player or on the host's game. Only that game should change the world.
    int (*is_host)(void);

    // Luau: the C API (NULL when the game build is unknown), and a function every machine script gets as lib.name
    // (lib "loader" or a table of your own, made when missing). Add functions from OdlPluginMain: scripts made after
    // the call get them.
    const OdlLua* lua;
    int (*lua_function)(const char* mod, const char* lib, const char* name, OdlLuaFn fn);
} OdlHost;

typedef int (*OdlPluginMainFn)(const OdlHost* host);

#ifdef __cplusplus
}
#endif

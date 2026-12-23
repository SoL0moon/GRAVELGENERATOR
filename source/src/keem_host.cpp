// See keem_host.h.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "modloader.h"
#include "keem_host.h"
#include <cstdarg>
#include <cstddef>
#include <cstdio>

// both tables are the game's Luau C API in the same order
static_assert(sizeof(MLLuau) == sizeof(OdlLua) && offsetof(MLLuau, pushvector) == offsetof(OdlLua, pushvector) &&
              offsetof(MLLuau, checknumber) == offsetof(OdlLua, checknumber) && offsetof(MLLuau, error) == offsetof(OdlLua, error));

namespace {
    const MLApi* k = nullptr;

    void Log(const char* mod, const char* fmt, ...) {
        char b[1024];
        va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
        k->Log(mod, "%s", b);
    }
    int OnTick(const char* mod, OdlSiteFn fn) { return k->Subscribe(mod, ML_TICK, (void*)fn); }
    int OnFrame(const char* mod, OdlSiteFn fn) { return k->Subscribe(mod, ML_FRAME, (void*)fn); }
    void DeclareSetting(const char*, const char*, const char*, const char*) {}   // they are in this version's mod.toml
    void Card(const OdlCard* c) {
        MLCard m = {};
        m.title = c->title; m.state = c->state; m.keys = c->keys; m.hint = c->hint;
        for (int i = 0; i < 3; ++i) { m.key[i] = c->key[i]; m.what[i] = c->what[i]; }
        k->Card(&m);
    }
    int IsHost() { int p = 0; return !k->Session(&p) || p == 0; }
    int LuaFunction(const char* mod, const char* lib, const char* name, OdlLuaFn fn) { return k->LuauFunction(mod, lib, name, fn); }
}

const OdlHost* KeemHost() {
    static OdlHost h = {};
    k = MLBind();
    if (!k) return nullptr;
    HMODULE owner = nullptr;                               // the version.dll the table came from
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)(void*)k->Log, &owner) && GetProcAddress(owner, "OdlHostApi")) return nullptr;
    if (k->version < 5) {
        k->Log("gravelfeeder", "this Dirt Town Mod Loader is too old (API %d, needs 5): install 4.1.0 or newer", k->version);
        return nullptr;
    }
    h.version = ODL_API_VERSION;
    h.loader_version = k->loader_version;
    h.game_id = k->game_id ? k->game_id : "";
    h.game = k->game;
    h.log = &Log;
    h.on_tick = &OnTick; h.on_frame = &OnFrame;
    h.declare_setting = &DeclareSetting;
    h.setting = k->Setting; h.set_setting = k->SetSetting;
    h.key_held = k->KeyHeld; h.key_pressed = k->KeyPressed; h.key_label = k->KeyName;
    h.card = &Card; h.toast = k->Toast;
    h.machine_name = k->MachineName; h.player_pos = k->PlayerPos;
    h.is_host = &IsHost;
    h.lua = reinterpret_cast<const OdlLua*>(k->luau);      // null: extended luau is off
    h.lua_function = &LuaFunction;
    // site, machine_count, machine, machine_pos: not in this loader's API, not used here (game8bc.cpp reads them)
    return &h;
}

void KeemSayLuauOff() {
    k->Log("gravelfeeder", "extended luau is OFF: the GRAVELFEEDER does nothing. Set extended luau = true in "
                           "mod_configs\\mod_loader.ini and restart the game");
    k->Toast("GRAVELFEEDER: set extended luau = true in mod_configs\\mod_loader.ini, then restart the game");
}

// When I wrote this code, only God and I knew how it worked. Now, only God knows.
// gravelfeeder.dll - GRAVELFEEDER and GRAVELFEEDER BIG: the card at the bottom centre, the keys, and loading the
// trucks parked under the belt. Rewritten for game build 8bc760ee0dcf (the 1.5.0 source was lost).
//
// The machines' scripts (gravelfeeder_step.luau / trackfeeder_step.luau) do the ground pile themselves; they call
//   gravelfeeder.register()                        -> id
//   gravelfeeder.report(id, x, y, z, state, total, rate, dx, dz, wants, bedsOnly, kind) -> cmd, loading, full
//   gravelfeeder.debug(id)                         -> enabled, ...
// report() hands in the card and the keys for the feeder nearest the player and tells the script whether this DLL is
// loading a truck under its belt (then the script pours nothing on the ground). The loading itself runs in the tick.
//
// Truck loading uses the game's own bed fills, the way Dirt Town Casual (formerly Trainer Plus, nykez, MIT licence)
// calls them; see game8bc.h.
#include <windows.h>
#include "opendirt.h"
#include "game8bc.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static const char* const MOD = "gravelfeeder";
static const OdlHost* ml = nullptr;
static const OdlLua* lu = nullptr;
static bool g_loading = false;                             // the game build is known: trucks can be loaded
static CRITICAL_SECTION g_cs;

namespace {
    const char* const kM3 = "m\xC2\xB3";
    const char* const kDash = "\xE2\x80\x93";
    constexpr double kNear = 12.0;                         // the card and keys within this of the feeder (m)
    constexpr double kSelf = 3.0;                          // a bed this close to the feeder is its own (hopper)

    struct Feeder {
        int id = 0;
        g8::V3 p;                                          // the feeder (its frame)
        double dx = 0, dz = 0;                             // where the belt drops
        int state = 0;
        double total = 0, rate = 50;
        bool wants = false, bedsOnly = false;
        int kind = 0;
        ULONGLONG seen = 0;                                // last report (ms)
        // loading
        bool loading = false, full = false;
        int fullHits = 0;
        double acc = 0, intoTrucks = 0, aboard = -1;
        ULONGLONG lastFill = 0;
        std::uintptr_t bedMachine = 0;
        char bedName[48] = "";
        double bedDist = -1;
        g8::V3 bedPos;
    };
    std::vector<Feeder> g_feeders;
    int g_nextId = 1;
    int g_nearest = 0;                                     // the id that gets the keys and the card
    double g_zone = 5.5;
    ULONGLONG g_zoneRead = 0;
    int g_gravel = -1;
    std::uintptr_t g_site = 0;
    int g_tick = 0;
    bool g_toldNoGravel = false;

    Feeder* Find(int id) { for (auto& f : g_feeders) if (f.id == id) return &f; return nullptr; }
    bool IsHost() {
        return !ml || ml->is_host();
    }
    void ReadZone() {
        ULONGLONG now = GetTickCount64();
        if (now - g_zoneRead < 1000) return;
        g_zoneRead = now;
        char v[32] = "";
        if (ml->setting(MOD, "zone", v, sizeof v) > 0) {
            double z = atof(v);
            if (z >= 1.0 && z <= 15.0) g_zone = z;
        }
    }
    void SetZone(double z) {
        if (z < 1.0) z = 1.0;
        if (z > 15.0) z = 15.0;
        g_zone = z;
        char v[32];
        snprintf(v, sizeof v, "%.2f", z);
        ml->set_setting(MOD, "zone", v);
        ml->log(MOD, "loading zone %.2f m", z);
        char t[64];
        snprintf(t, sizeof t, "GRAVELFEEDER zone: %.2f m", z);
        ml->toast(t);
    }

    // the nearest bed to the drop point that is not the feeder's own; dist -1 when there is none
    bool NearestBed(std::uintptr_t s, const Feeder& f, g8::Bed& best, double& bestD, g8::V3& at, char* name, std::size_t nn) {
        bestD = -1;
        const std::size_t n = g8::MachineCount(s);
        for (std::size_t i = 0; i < n; ++i) {
            std::uintptr_t m = g8::Machine(s, i);
            g8::Bed b;
            if (!m || !g8::BedOf(s, m, b)) continue;
            g8::V3 p;
            if (!g8::MachinePos(m, p)) continue;
            char nm[48] = "";
            g8::MachineName(m, nm, sizeof nm);
            if (strstr(nm, "feeder")) continue;
            const double sx = p.x - f.p.x, sz = p.z - f.p.z;
            if (sx * sx + sz * sz < kSelf * kSelf) continue;
            const double ax = p.x - f.dx, az = p.z - f.dz, d = std::sqrt(ax * ax + az * az);
            if (bestD < 0 || d < bestD) { bestD = d; best = b; at = p; strncpy_s(name, nn, nm, _TRUNCATE); }
        }
        return bestD >= 0;
    }

    void LoadTrucks(std::uintptr_t s) {
        const ULONGLONG now = GetTickCount64();
        const bool host = IsHost();
        for (auto& f : g_feeders) {
            if (now - f.seen > 1500) { f.loading = false; continue; }   // its script stopped reporting
            if (!g_loading || !host || !f.wants) { f.loading = false; f.full = false; f.acc = 0; f.lastFill = now; continue; }
            if (g_tick % 6) continue;                      // every 6 ticks (0.1 s): look for a bed, lay what fell
            g8::Bed b; double d = -1; g8::V3 at; char nm[48] = "";
            NearestBed(s, f, b, d, at, nm, sizeof nm);
            f.bedDist = d; f.bedPos = at; strncpy_s(f.bedName, nm, _TRUNCATE);
            const bool under = d >= 0 && d <= g_zone;
            if (!under) {
                if (f.loading) ml->log(MOD, "no truck under the belt any more (%.1f m in all into trucks)", f.intoTrucks);
                f.loading = false; f.full = false; f.fullHits = 0; f.acc = 0; f.bedMachine = 0; f.lastFill = now;
                continue;
            }
            if (b.machine != f.bedMachine) {
                f.bedMachine = b.machine; f.full = false; f.fullHits = 0; f.acc = 0; f.lastFill = now;
                ml->log(MOD, "loading %s (%s, container %d), %.1f m from the drop point", nm,
                        b.kind == g8::BedKind::Tipper ? "tipper box" : "bed", b.container, d);
            }
            f.loading = true;
            f.aboard = g8::Aboard(s, b);
            // gravel falls at the feeder's rate; laid every 6 ticks
            double dt = double(now - f.lastFill) / 1000.0;
            f.lastFill = now;
            if (dt < 0 || dt > 1.0) dt = 0.1;
            f.acc = std::fmin(f.acc + f.rate / 60.0 * dt, f.rate / 60.0 * 2.0 + 0.05);
            if (f.acc < 0.02) continue;
            if (g_gravel < 0) g_gravel = g8::MaterialIndex(s, "gravel");
            if (g_gravel < 0) {
                if (!g_toldNoGravel) { g_toldNoGravel = true; ml->log(MOD, "fill_near: no material called gravel"); }
                f.loading = false;
                continue;
            }
            if (f.full && f.fullHits % 20) { ++f.fullHits; f.acc = 0; continue; }   // full: try again every 2 s
            char err[160] = "";
            const double want = f.acc;
            const double laid = g8::FillBed(s, b, g_gravel, want, err, sizeof err);
            if (laid < 0) {
                static char lastErr[160] = "";
                if (strcmp(lastErr, err)) { strcpy_s(lastErr, err); ml->log(MOD, "fill refused: %s", err); }
                f.loading = false;
                continue;
            }
            f.acc = 0;
            f.intoTrucks += laid;
            if (laid < want * 0.3) {
                if (++f.fullHits >= 3 && !f.full) { f.full = true; ml->log(MOD, "%s is full (%.1f m3 aboard)", nm, f.aboard); }
            } else {
                if (f.full) ml->log(MOD, "%s takes gravel again", nm);
                f.full = false; f.fullHits = 0;
            }
        }
    }

    void OnTick(std::uintptr_t site) {
        EnterCriticalSection(&g_cs);
        __try {
            if (site != g_site) { g_site = site; g_gravel = -1; }
            ++g_tick;
            ReadZone();
            if (site) LoadTrucks(site);
        } __finally {
            LeaveCriticalSection(&g_cs);
        }
    }

    // ---- the card and the keys
    void Card(const Feeder& f) {
        static char state[160], hint[200], k0[24], k1[24], k2[24];
        const char* title = f.kind == 1 ? "GRAVELFEEDER BIG" : "GRAVELFEEDER";
        switch (f.state) {
        case 0: snprintf(state, sizeof state, "OFF"); break;
        case 1: snprintf(state, sizeof state, "ON %s gravel running (%.0f %s/min)", kDash, f.rate, kM3); break;
        case 2: snprintf(state, sizeof state, "ON %s pile full, waiting", kDash); break;
        case 3: snprintf(state, sizeof state, "ERROR %s see mods\\opendirt.log", kDash); break;
        case 4: snprintf(state, sizeof state, "ON %s a vehicle is under the belt, waiting", kDash); break;
        case 5: snprintf(state, sizeof state, "ON %s loading a truck (%.0f %s/min)", kDash, f.rate, kM3); break;
        case 6: snprintf(state, sizeof state, "ON %s bed full, waiting", kDash); break;
        case 7: snprintf(state, sizeof state, "ON %s waiting for a truck under the belt", kDash); break;
        default: snprintf(state, sizeof state, "%d", f.state);
        }
        const char* mode = f.bedsOnly ? "BEDS ONLY" : "BED + GROUND";
        if (!g_loading)
            snprintf(hint, sizeof hint, "Mode %s %s %.1f %s gravel so far %s truck loading off on this game version", mode, kDash, f.total, kM3, kDash);
        else if (f.loading)
            snprintf(hint, sizeof hint, "Mode %s %s %s: %.1f %s aboard %s %.1f %s gravel so far, %.1f %s into trucks", mode, kDash,
                     f.bedName, f.aboard < 0 ? 0.0 : f.aboard, kM3, kDash, f.total + f.intoTrucks, kM3, f.intoTrucks, kM3);
        else if (!f.bedsOnly)
            snprintf(hint, sizeof hint, "Mode %s %s No bed under the belt: pile on the ground %s %.1f %s gravel so far, %.1f %s into trucks",
                     mode, kDash, kDash, f.total + f.intoTrucks, kM3, f.intoTrucks, kM3);
        else
            snprintf(hint, sizeof hint, "Mode %s %s %.1f %s gravel so far, %.1f %s into trucks", mode, kDash, f.total + f.intoTrucks, kM3,
                     f.intoTrucks, kM3);
        OdlCard c = {};
        c.title = title;
        c.state = state;
        c.keys = 3;
        ml->key_label(MOD, f.state == 0 ? "an" : "aus", k0, sizeof k0);
        c.key[0] = k0; c.what[0] = f.state == 0 ? "Switch on" : "Switch off";
        ml->key_label(MOD, "modus", k1, sizeof k1);
        c.key[1] = k1; c.what[1] = f.bedsOnly ? "Mode: bed + ground" : "Mode: beds only";
        ml->key_label(MOD, f.rate >= 99 ? "weniger" : "mehr", k2, sizeof k2);
        c.key[2] = k2; c.what[2] = f.rate >= 99 ? "50 m\xC2\xB3/min" : "100 m\xC2\xB3/min";
        c.hint = hint;
        ml->card(&c);
    }

    // which feeder the player is next to (within kNear); 0: none
    int NearestToPlayer() {
        double pp[3];
        if (!g_site || !ml->player_pos(g_site, pp)) return 0;
        const ULONGLONG now = GetTickCount64();
        int best = 0; double bd = kNear * kNear;
        for (auto& f : g_feeders) {
            if (now - f.seen > 1500) continue;
            const double ax = pp[0] - f.p.x, ay = pp[1] - f.p.y, az = pp[2] - f.p.z, d = ax * ax + ay * ay + az * az;
            if (d < bd) { bd = d; best = f.id; }
        }
        return best;
    }

    // ---- Luau
    int L_register(void* L) {
        EnterCriticalSection(&g_cs);
        Feeder f; f.id = g_nextId++; f.seen = GetTickCount64(); f.lastFill = f.seen;
        g_feeders.push_back(f);
        const int id = f.id;
        LeaveCriticalSection(&g_cs);
        lu->pushinteger(L, id);
        return 1;
    }
    // report(id, x, y, z, state, total, rate, dx, dz, wants, bedsOnly, kind) -> cmd, loading, full
    int L_report(void* L) {
        const int id = lu->checkinteger(L, 1);
        const double x = lu->checknumber(L, 2), y = lu->checknumber(L, 3), z = lu->checknumber(L, 4);
        const int state = lu->checkinteger(L, 5);
        const double total = lu->checknumber(L, 6), rate = lu->checknumber(L, 7);
        const double dx = lu->checknumber(L, 8), dz = lu->checknumber(L, 9);
        const int wants = lu->checkinteger(L, 10);
        const int bedsOnly = lu->type(L, 11) == 3 ? lu->checkinteger(L, 11) : 0;
        const int kind = lu->type(L, 12) == 3 ? lu->checkinteger(L, 12) : 0;
        int cmd = -1; bool loading = false, full = false;
        EnterCriticalSection(&g_cs);
        Feeder* f = Find(id);
        if (f) {
            f->p = { x, y, z }; f->dx = dx; f->dz = dz; f->state = state; f->total = total; f->rate = rate;
            f->wants = wants != 0; f->bedsOnly = bedsOnly != 0; f->kind = kind; f->seen = GetTickCount64();
            loading = f->loading && f->wants; full = f->full;
            // the keys and the card go to the feeder the player stands nearest (KeyPressed is once per press)
            static ULONGLONG pickedAt = 0;
            const ULONGLONG now = GetTickCount64();
            if (now - pickedAt > 100) { g_nearest = NearestToPlayer(); pickedAt = now; }
            if (g_nearest == id) {
                if (ml->key_pressed(MOD, "an")) cmd = 1;
                else if (ml->key_pressed(MOD, "aus")) cmd = 0;
                else if (ml->key_pressed(MOD, "modus")) cmd = 4;
                else if (ml->key_pressed(MOD, "mehr")) cmd = 5;
                else if (ml->key_pressed(MOD, "weniger")) cmd = 6;
                if (ml->key_pressed(MOD, "zone_plus")) SetZone(g_zone + 0.25);
                if (ml->key_pressed(MOD, "zone_minus")) SetZone(g_zone - 0.25);
                Card(*f);
            }
        }
        LeaveCriticalSection(&g_cs);
        if (cmd >= 0) lu->pushinteger(L, cmd); else lu->pushnil(L);
        lu->pushboolean(L, loading);
        lu->pushboolean(L, full);
        return 3;
    }
    // debug(id) -> enabled, found, name, dist, bx, by, bz, limit, loading, full, aboard (the debug view is off)
    int L_debug(void* L) {
        lu->pushboolean(L, 0);
        return 1;
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) { DisableThreadLibraryCalls(h); InitializeCriticalSection(&g_cs); }
    return TRUE;
}

// the keys and the zone, as players find them in mod_configs\gravelfeeder.ini
static void DeclareSettings() {
    ml->declare_setting(MOD, "an", "Y", "Switches the GRAVELFEEDER nearby on.");
    ml->declare_setting(MOD, "aus", "X", "Switches the GRAVELFEEDER nearby off.");
    ml->declare_setting(MOD, "modus", "Alt+Y", "Changes the mode of the GRAVELFEEDER nearby: bed + ground (a pile when no truck is under the belt) or beds only.");
    ml->declare_setting(MOD, "mehr", "PageUp", "Sets the GRAVELFEEDER nearby to 100 m3 per minute.");
    ml->declare_setting(MOD, "weniger", "PageDown", "Sets the GRAVELFEEDER nearby to 50 m3 per minute.");
    ml->declare_setting(MOD, "zone", "5.5", "How close (m) a truck's point must be to the drop point to be loaded. Alt+PageUp / Alt+PageDown change it in the game.");
    ml->declare_setting(MOD, "zone_plus", "Alt+PageUp", "Makes the loading zone 0.25 m bigger.");
    ml->declare_setting(MOD, "zone_minus", "Alt+PageDown", "Makes the loading zone 0.25 m smaller.");
}

extern "C" __declspec(dllexport) int OdlPluginMain(const OdlHost* host) {
    if (!host || host->version < ODL_API_VERSION) return 0;
    ml = host;
    DeclareSettings();
    g_loading = g8::Init(ml->game, ml->game_id);
    if (g_loading) ml->log(MOD, "truck loading ON: %s", g8::Status());
    else ml->log(MOD, "truck loading OFF (only the ground pile): %s", g8::Status());
    const bool tick = ml->on_tick(MOD, &OnTick) != 0;
    lu = ml->lua;
    bool fns = false;
    if (lu) {
        fns = ml->lua_function(MOD, "gravelfeeder", "register", &L_register) &&
              ml->lua_function(MOD, "gravelfeeder", "report", &L_report) &&
              ml->lua_function(MOD, "gravelfeeder", "debug", &L_debug);
    } else {
        ml->log(MOD, "the loader has no Luau on this game build: the GRAVELFEEDER controls do nothing");
    }
    char on[24] = "", off[24] = "", mode[24] = "";
    ml->key_label(MOD, "an", on, sizeof on); ml->key_label(MOD, "aus", off, sizeof off); ml->key_label(MOD, "modus", mode, sizeof mode);
    ml->log(MOD, "ready: tick %s, Luau functions %s; keys on %s, off %s, mode %s", tick ? "yes" : "no", fns ? "added" : "missing", on, off, mode);
    return 1;
}

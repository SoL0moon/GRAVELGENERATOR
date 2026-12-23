// When I wrote this code, only God and I knew how it worked. Now, only God knows.
// gravelfeeder.dll - GRAVELFEEDER and GRAVELFEEDER BIG: the card at the bottom centre, the keys, and loading the
// trucks parked under the belt. Rewritten for game build 8bc760ee0dcf (the 1.5.0 source was lost).
//
// The machines' scripts (gravelfeeder_step.luau / trackfeeder_step.luau) do the ground pile themselves; they call
//   gravelfeeder.register()                        -> id
//   gravelfeeder.report(id, x, y, z, state, total, rate, dx, dz, wants, bedsOnly, kind) -> cmd, loading, full
//   gravelfeeder.debug(id)                         -> enabled, ...
//   gravelfeeder.pour(id, m3, speed, x, y, z, dx, dy, dz, ax, ay, az, half) -> m3 fallen since the last call, full
//   gravelfeeder.ground(x, z)                      -> the ground's height where grains live, or nil
//       pour: real gravel grains out of the chute: m3 more, falling at speed (m/s) along d from the mouth at x, y, z; the
//       mouth is 2 * half wide along a. nil: not on this game (then the script pours on the ground as before)
// report() hands in the card and the keys for the feeder nearest the player and tells the script whether this DLL is
// loading a truck under its belt (then the script pours nothing on the ground). The loading itself runs in the tick.
//
// Truck loading uses the game's own bed fills, the way Dirt Town Casual (formerly Trainer Plus, nykez, MIT licence)
// calls them; see game8bc.h.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "opendirt.h"
#include "game8bc.h"
#include "keem_host.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numeric>
#include <vector>

static const char* const MOD = "gravelfeeder";
static const OdlHost* ml = nullptr;
static const OdlLua* lu = nullptr;
static bool g_loading = false;                             // the game build is known: trucks can be loaded
static CRITICAL_SECTION g_cs;
static bool g_keem = false;                                // on the Dirt Town Mod Loader: its log, its shorter card

namespace {
    const char* const kM3 = "m\xC2\xB3";
    const char* const kDash = "\xE2\x80\x93";
    constexpr int kKeepFree = g8::kGrainPool - 120000;     // at most 120000 loose grains (150 m3) on the site, for the frame rate
    constexpr double kNear = 12.0;                         // the card and keys within this of the feeder (m)
    constexpr double kZone = 5.5;                          // only when the game's bed areas cannot be read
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
        double bedRate = 0;                                // m3/min into a truck: slower where real gravel falls, it spreads better
        double aboardAt = 0, intoAt = 0;                   // aboard and intoTrucks when this truck came under the belt
        ULONGLONG lastFill = 0;
        std::uintptr_t bedMachine = 0;
        char bedName[48] = "";
        double bedDist = -1;
        // falling gravel
        double pourAcc = 0, poured = 0, travel = 0, speed = 3, half = 0.4;
        g8::V3 mouth, dir, across;
        bool poolFull = false;
        double fellAll = 0;
        ULONGLONG told = 0, mouthAt = 0;
        bool toBed = false, toldBed = false; double share = 1;                // the grains fall into the bed under the mouth
        std::vector<std::pair<ULONGLONG, double>> air;     // what fell lately: not in the load yet
        unsigned layer = 0;
        g8::V3 bedPos;
    };
    std::vector<Feeder> g_feeders;
    int g_nextId = 1;
    int g_nearest = 0;                                     // the id that gets the keys and the card
    int g_gravel = -1;
    std::uintptr_t g_site = 0;
    int g_tick = 0;
    bool g_toldNoGravel = false;

    Feeder* Find(int id) { for (auto& f : g_feeders) if (f.id == id) return &f; return nullptr; }
    bool IsHost() {
        return !ml || ml->is_host();
    }
    // the bed under the belt: the gravel must come down inside the bed's own area. d: how far that machine's middle is.
    // stream: the gravel leaves a chute (its fall is worked out); otherwise the drop point, or just behind the belt's end
    bool BedUnder(std::uintptr_t s, const Feeder& f, bool stream, g8::Bed& best, double& bestD, g8::V3& at, char* name, std::size_t nn, g8::Stream& st) {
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
            if (d > 30 || (bestD >= 0 && d >= bestD)) continue;
            g8::Stream one;
            bool under;
            if (!g8::BedsReady()) under = d <= kZone;
            else if (stream) {
                const g8::V3 v = { f.dir.x * f.speed, f.dir.y * f.speed, f.dir.z * f.speed };
                under = g8::StreamIntoBed(s, b, f.mouth, v, 0.3, one);
            } else under = g8::PointOverBed(s, b, f.dx, f.dz) ||
                           g8::PointOverBed(s, b, f.p.x + 0.89 * (f.dx - f.p.x), f.p.z + 0.89 * (f.dz - f.p.z));
            if (under) { st = one; bestD = d; best = b; at = p; strncpy_s(name, nn, nm, _TRUNCATE); }
        }
        return bestD >= 0;
    }

    // setting "mulde": m3 per minute while real gravel falls into a bed
    double BedRate() {
        static ULONGLONG at = 0; static double v = 25;
        const ULONGLONG now = GetTickCount64();
        if (at && now - at < 1000) return v;
        at = now;
        char t[32] = "";
        const double w = ml->setting(MOD, "mulde", t, sizeof t) > 0 ? atof(t) : 0;
        v = w >= 5 && w <= 100 ? w : 25;
        return v;
    }
    void LoadTrucks(std::uintptr_t s) {
        const ULONGLONG now = GetTickCount64();
        const bool host = IsHost();
        for (auto& f : g_feeders) {
            if (now - f.seen > 1500) { f.loading = false; f.toBed = false; continue; }   // its script stopped reporting
            if (!g_loading || !host || !f.wants) { f.toBed = false; f.loading = false; f.full = false; f.acc = 0; f.lastFill = now; continue; }
            if (g_tick % 6) continue;                      // every 6 ticks (0.1 s): look for a bed, lay what fell
            g8::Bed b; double d = -1; g8::V3 at; char nm[48] = ""; g8::Stream st;
            const bool stream = g8::GrainsReady() && now - f.mouthAt < 300;   // it has a chute real gravel falls from
            f.bedRate = stream ? std::fmin(f.rate, BedRate()) : f.rate;
            const bool hit = BedUnder(s, f, stream, b, d, at, nm, sizeof nm, st);
            f.bedDist = d; f.bedPos = at; strncpy_s(f.bedName, nm, _TRUNCATE);
            const bool under = hit;
            if (!under) {
                if (f.loading) ml->log(MOD, "no truck under the belt any more (%.1f m3 in all into trucks)", f.intoTrucks);
                f.loading = false; f.full = false; f.fullHits = 0; f.acc = 0; f.bedMachine = 0; f.lastFill = now;
                f.toBed = f.toldBed = false; f.air.clear();
                continue;
            }
            if (b.machine != f.bedMachine) {
                f.toBed = f.toldBed = false; f.air.clear();
                f.aboardAt = std::fmax(0.0, g8::Aboard(s, b)); f.intoAt = f.intoTrucks;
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
            f.acc = std::fmin(f.acc + f.bedRate / 60.0 * dt, f.bedRate / 60.0 * 2.0 + 0.05);
            if (f.acc < 0.02) continue;
            if (g_gravel < 0) g_gravel = g8::MaterialIndex(s, "gravel");
            if (g_gravel < 0) {
                if (!g_toldNoGravel) { g_toldNoGravel = true; ml->log(MOD, "fill_near: no material called gravel"); }
                f.loading = false;
                continue;
            }
            // a feeder with a chute lets real grains fall in; the last bit gets the game's own fill as before
            f.toBed = false;
            if (stream && !f.full && g8::GrainsFree(s) > kKeepFree + 2000) {
                double air = 0;
                const ULONGLONG age = ULONGLONG((st.fall + 0.8) * 1000);      // falling, then coming to rest
                f.air.erase(std::remove_if(f.air.begin(), f.air.end(), [&](const auto& q) { return now - q.first > age; }), f.air.end());
                for (const auto& q : f.air) air += q.second;
                f.toBed = !st.heaped && st.room - air > 0.4;
                f.share = st.high ? 0.4 : 1;                  // a heap under the chute: the rest goes to the bed's low corners
                if (!f.toBed && !st.heaped && air > 0.05) { f.acc = 0; continue; }   // nearly full: what is in the air lands first
                if (f.toBed != f.toldBed) {
                    f.toldBed = f.toBed;
                    ml->log(MOD, f.toBed ? "gravel falls into %s (room for %.1f m3)" : "%s: the rest is laid in (room for %.1f m3)", nm, st.room);
                }
            }
            if (f.toBed) {
                f.acc *= 1 - f.share;
                f.fullHits = 0;
                if (f.share >= 1) continue;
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

    // Falling gravel. Grains are 0.1 m across; they leave the mouth in layers one grain apart (so none starts inside
    // another, which would throw them about), as many in a layer as the rate needs, at most kRows rows.
    constexpr double kSpacing = 0.104;
    constexpr int kRows = 3;
    double Jitter() { static unsigned r = 0x9E3779B9u; r ^= r << 13; r ^= r >> 17; r ^= r << 5; return double(r) / 4294967295.0 * 2 - 1; }
    void PourGrains(std::uintptr_t s) {
        const ULONGLONG now = GetTickCount64();
        for (auto& f : g_feeders) {
            if (now - f.seen > 500 || !IsHost()) { f.pourAcc = 0; continue; }
            if (f.toBed && f.loading) f.pourAcc = std::fmin(f.pourAcc + f.bedRate / 3600.0 * f.share, 0.15);   // m3/min, 60 ticks a second
            if (f.pourAcc < g8::kGrainM3) continue;
            if (g_gravel < 0) g_gravel = g8::MaterialIndex(s, "gravel");
            if (g_gravel < 0) { f.poolFull = true; continue; }
            const int room = g8::GrainsFree(s);
            if (now - f.told > 15000) {
                f.told = now;
                ml->log(MOD, "falling gravel: %d loose grains on the site, %.1f m3 fallen since switched on", g8::kGrainPool - room, f.fellAll);
            }
            const bool noRoom = room < (f.poolFull ? kKeepFree + 2000 : kKeepFree);
            if (noRoom != f.poolFull) {
                f.poolFull = noRoom;
                ml->log(MOD, noRoom ? "too many loose grains on the site (%d free): waiting" : "room for grains again (%d free)", room);
            }
            if (noRoom) { f.pourAcc = 0; continue; }
            f.travel += f.speed / 60.0;
            if (f.travel < kSpacing) continue;
            const double over = std::fmin(f.travel - kSpacing, kSpacing * 0.9);   // how far this layer is out already
            f.travel = over;
            const int cols = std::max(1, int(2 * f.half / kSpacing));
            const int want = std::min(int(f.pourAcc / g8::kGrainM3), cols * kRows);
            const g8::V3 &d = f.dir, &a = f.across;
            const g8::V3 r = { a.y * d.z - a.z * d.y, a.z * d.x - a.x * d.z, a.x * d.y - a.y * d.x };
            const int first = int(++f.layer * 5u % unsigned(cols * kRows));
            int stride = 7;                                    // spreads the grains over the mouth: every slot once
            while (std::gcd(stride, cols * kRows) != 1) ++stride;
            int fellNow = 0;
            for (int k = 0; k < want; ++k) {
                const int slot = (first + k * stride) % (cols * kRows);
                const double u = (slot % cols - (cols - 1) * 0.5) * kSpacing, w = (slot / cols - (kRows - 1) * 0.5) * kSpacing;
                const double sp = f.speed * (1 + 0.03 * Jitter()), ju = 0.12 * Jitter(), jw = 0.12 * Jitter();
                const g8::V3 p = { f.mouth.x + d.x * over + a.x * u + r.x * w, f.mouth.y + d.y * over + a.y * u + r.y * w,
                                   f.mouth.z + d.z * over + a.z * u + r.z * w };
                const g8::V3 v = { d.x * sp + a.x * ju + r.x * jw, d.y * sp + a.y * ju + r.y * jw, d.z * sp + a.z * ju + r.z * jw };
                if (!g8::SpawnGrain(s, p, v, g_gravel)) break;
                f.pourAcc -= g8::kGrainM3;
                ++fellNow;
            }
            const double m3 = fellNow * g8::kGrainM3;
            f.fellAll += m3;
            if (f.toBed && f.loading) { f.intoTrucks += m3; f.air.emplace_back(now, m3); } else f.poured += m3;
            if (!g8::GrainsReady()) ml->log(MOD, "%s", g8::GrainStatus());
        }
    }

    void OnTick(std::uintptr_t site) {
        EnterCriticalSection(&g_cs);
        __try {
            if (site != g_site) { g_site = site; g_gravel = -1; }
            ++g_tick;
            if (site) LoadTrucks(site);
            if (site && g8::GrainsReady()) PourGrains(site);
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
        case 3: snprintf(state, sizeof state, "ERROR %s see mods\\%s", kDash, g_keem ? "modloader.log" : "opendirt.log"); break;
        case 4: snprintf(state, sizeof state, "ON %s a vehicle is under the belt, waiting", kDash); break;
        case 5: snprintf(state, sizeof state, "ON %s loading a truck (%.0f %s/min)", kDash, f.bedRate, kM3); break;
        case 6: snprintf(state, sizeof state, "ON %s bed full, waiting", kDash); break;
        case 7: snprintf(state, sizeof state, "ON %s waiting for a truck under the belt", kDash); break;
        default: snprintf(state, sizeof state, "%d", f.state);
        }
        const char* mode = f.bedsOnly ? "BEDS ONLY" : "BED + GROUND";
        if (g_keem)                                         // its card takes 95 bytes here
            snprintf(hint, sizeof hint, "%s - %.1f %s so far, %.1f %s into trucks%s", mode, f.total + f.intoTrucks, kM3, f.intoTrucks, kM3,
                     !g_loading ? " (loading off)" : "");
        else if (!g_loading)
            snprintf(hint, sizeof hint, "Mode %s %s %.1f %s gravel so far %s truck loading off on this game version", mode, kDash, f.total, kM3, kDash);
        else if (f.loading)
            snprintf(hint, sizeof hint, "Mode %s %s %s: %.1f %s aboard %s %.1f %s gravel so far, %.1f %s into trucks", mode, kDash,
                     f.bedName, f.aboardAt + f.intoTrucks - f.intoAt, kM3,   // the game counts loose grains only once they settle
                     kDash, f.total + f.intoTrucks, kM3, f.intoTrucks, kM3);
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
                Card(*f);
            }
        }
        LeaveCriticalSection(&g_cs);
        if (cmd >= 0) lu->pushinteger(L, cmd); else lu->pushnil(L);
        lu->pushboolean(L, loading);
        lu->pushboolean(L, full);
        return 3;
    }
    int L_ground(void* L) {
        const double x = lu->checknumber(L, 1), z = lu->checknumber(L, 2);
        double y = 0;
        if (g_site && g8::GroundY(g_site, x, z, y)) lu->pushnumber(L, y); else lu->pushnil(L);
        return 1;
    }
    int L_pour(void* L) {
        const int id = lu->checkinteger(L, 1);
        double n[12];
        bool sane = true;
        for (int i = 0; i < 12; ++i) { n[i] = lu->checknumber(L, i + 2); sane = sane && std::isfinite(n[i]); }
        if (!sane || !g8::GrainsReady() || !IsHost()) { lu->pushnil(L); return 1; }
        double fell = 0; bool full = false, known = false;
        EnterCriticalSection(&g_cs);
        if (Feeder* f = Find(id)) {
            known = true;
            f->pourAcc = std::fmin(f->pourAcc + std::fmax(n[0], 0.0), 0.15);
            f->speed = std::fmin(std::fmax(n[1], 0.5), 6.0);      // under one grain a tick, so no layer is skipped
            f->mouth = { n[2], n[3], n[4] };
            f->dir = { n[5], n[6], n[7] };
            f->across = { n[8], n[9], n[10] };
            f->half = std::fmin(std::fmax(n[11], 0.1), 1.0);
            f->mouthAt = GetTickCount64();
            fell = f->poured; f->poured = 0; full = f->poolFull;
        }
        LeaveCriticalSection(&g_cs);
        if (!known) { lu->pushnil(L); return 1; }
        lu->pushnumber(L, fell);
        lu->pushboolean(L, full);
        return 2;
    }
    // debug(id) -> enabled, found, name, dist, bx, by, bz, limit, loading, full, aboard (the debug view is off)
    int L_debug(void* L) {
        lu->pushboolean(L, 0);
        return 1;
    }
}

extern "C" __declspec(dllexport) int OdlPluginMain(const OdlHost* host);

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_cs);
        // Open Dirt Mod Loader calls OdlPluginMain; the Dirt Town Mod Loader only loads the DLL
        if (const OdlHost* host = KeemHost()) { g_keem = true; OdlPluginMain(host); }
    }
    return TRUE;
}

// the keys and the loading rate, as players find them in mod_configs\gravelfeeder.ini
static void DeclareSettings() {
    ml->declare_setting(MOD, "an", "Y", "Switches the GRAVELFEEDER nearby on.");
    ml->declare_setting(MOD, "aus", "X", "Switches the GRAVELFEEDER nearby off.");
    ml->declare_setting(MOD, "modus", "Alt+Y", "Changes the mode of the GRAVELFEEDER nearby: bed + ground (a pile when no truck is under the belt) or beds only.");
    ml->declare_setting(MOD, "mehr", "PageUp", "Sets the GRAVELFEEDER nearby to 100 m3 per minute.");
    ml->declare_setting(MOD, "weniger", "PageDown", "Sets the GRAVELFEEDER nearby to 50 m3 per minute.");
    ml->declare_setting(MOD, "mulde", "25", "Most m3 per minute while gravel falls into a truck bed (5 to 100). Slower spreads better.");
}

extern "C" __declspec(dllexport) int OdlPluginMain(const OdlHost* host) {
    if (!host || host->version < ODL_API_VERSION) return 0;
    ml = host;
    DeclareSettings();
    g_loading = g8::Init(ml->game, ml->game_id);
    if (g_loading) ml->log(MOD, "truck loading ON: %s", g8::Status());
    else ml->log(MOD, "truck loading OFF (only the ground pile): %s", g8::Status());
    ml->log(MOD, "falling gravel %s: %s", g8::GrainsReady() ? "ON" : "OFF", g8::GrainStatus());
    const bool tick = ml->on_tick(MOD, &OnTick) != 0;
    lu = ml->lua;
    bool fns = false;
    if (lu) {
        fns = ml->lua_function(MOD, "gravelfeeder", "register", &L_register) &&
              ml->lua_function(MOD, "gravelfeeder", "report", &L_report) &&
              ml->lua_function(MOD, "gravelfeeder", "debug", &L_debug) &&
              ml->lua_function(MOD, "gravelfeeder", "pour", &L_pour) &&
              ml->lua_function(MOD, "gravelfeeder", "ground", &L_ground);
    } else if (g_keem) {
        KeemSayLuauOff();
    } else {
        ml->log(MOD, "the loader has no Luau on this game build: the GRAVELFEEDER controls do nothing");
    }
    char on[24] = "", off[24] = "", mode[24] = "";
    ml->key_label(MOD, "an", on, sizeof on); ml->key_label(MOD, "aus", off, sizeof off); ml->key_label(MOD, "modus", mode, sizeof mode);
    ml->log(MOD, "ready: tick %s, Luau functions %s; keys on %s, off %s, mode %s", tick ? "yes" : "no", fns ? "added" : "missing", on, off, mode);
    return 1;
}

#include "game8bc.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace g8 {
namespace {
    const std::uint8_t* g_exe = nullptr;
    bool g_ready = false;
    char g_status[200] = "not checked yet";
    bool g_grains = false, g_beds = false;
    char g_grainStatus[200] = "not checked yet";

    // ---- build 8bc760ee0dcf
    const char* const kBuild = "8bc760ee0dcf";
    // the game routines, and the bytes each must start with
    struct Code { std::uint32_t rva; const char* hex; const char* name; };
    enum { R_FILL_BED, R_FILL_TIPPER, R_ABOARD, R_NO_BED, R_COUNT };
    const Code kRoutines[R_COUNT] = {
        { 0x11FBA60, "41554154555756534881ec28020000c4", "bed fill" },        // (site, machine, material, m3) -> m3
        { 0x11FC190, "415741564154555756534881ecf00000", "tipper fill" },     // (site, tipper, material, m3) -> m3
        { 0x03AE670, "488b512848c1e2054989c80f84a80100", "aboard" },          // (load) -> m3
        { 0x1BE6810, "c5f9efc04889c8c5fe7f01c5fe7f4120", "no bed" },          // Machine's default bed info
    };
    // the instructions in those routines that carry the offsets used here (so a build that moved a field is refused)
    const Code kFields[] = {
        { 0x11FBA95, "488b9168570100", "machines count (site+0x15768)" },
        { 0x11FBAD2, "4c8b8160570100", "machines (site+0x15760)" },
        { 0x11FBC45, "488b80d0010000", "bed info slot (vtable+0x1D0)" },
        { 0x11FBC74, "4180bc242001000000", "bed info's has-a-bed byte (+0x120)" },
        { 0x11FBF1C, "418b1424", "bed info's container (+0)" },
        { 0x11FC1F1, "8b8374160000", "tipper container (+0x1674)" },
        { 0x11FC27A, "48038610670100", "containers (site+0x16710)" },
        { 0x11FC26C, "4869c040030000", "container size (0x340)" },
        { 0x11FC296, "4c8db808010000", "container load (+0x108)" },
        { 0x11FC253, "4c3bb628db0100", "materials count (site+0x1DB28)" },
        { 0x11FC3C5, "4969c678010000", "material size (0x178)" },
        { 0x11FC3D0, "480386b8310000", "materials (site+0x31B8)" },
        { 0x11EE0A1, "488b8bd01d0100", "tippers (site+0x11DD0)" },
        { 0x11EE0BF, "8b8170160000", "a tipper's +0x1670 (next to its container)" },
    };
    // loose grains: (grain system, float pos[3], float vel[3], material) -> taken; the places the game calls it from
    constexpr std::uint32_t kQueueGrain = 0x13CEEE0, kGround = 0xD174B0;   // ground: (site, float x, float z) -> y
    const Code kGrainCode[] = {
        { 0x13CEEE0, "534883c480488b81180300004989ca39", "grain queue" },
        { 0x1112C5F, "488d8ec84a0000", "grain system (site+0x4AC8)" },
        { 0x1112C98, "488b9650db0100", "loose volume per material (site+0x1DB50)" },
        { 0x112D324, "488b96c84d0000", "free grains (grain system+0x300)" },
        { 0x112D32B, "2b96e04d0000", "queued grains (grain system+0x318)" },
        { 0x13D2945, "48c7830003000000000800", "grain pool (0x80000 places)" },
        { 0xD174B0, "4883ec48c5fa1081243a0000c5ea5ed0", "ground height" },
        { 0x1112C39, "e87248c0ff", "ground height under a new grain" },
    };
    // a bed's load: its grid and place (only for grains that fall into beds)
    const Code kBedCode[] = {
        { 0x11FF1DE, "803800", "container in use (+0)" },
        { 0x12015D0, "c5f8109bf0000000c5e8595330", "container's up axis (+0x30)" },
        { 0x12015F5, "c4e269984b20488b8c2448010000c4e271984340", "container's side axes (+0x20, +0x40)" },
        { 0x120161D, "c5fd584360", "container's place (+0x60)" },
        { 0x1200787, "c5ca588b10010000", "load grid x (load+8)" },
        { 0x120079D, "c4e239a99314010000", "load grid z (load+0xC)" },
        { 0x12006C1, "c57a10b318010000c57a10bb1c010000", "load cell size (load+0x10)" },
        { 0x3AE652, "410fafc001c8", "load cell order" },
        { 0x1BAD43A, "8b3e0faf7e04", "load grid size (load+0)" },
        { 0x1BAD448, "488b46204889f9488b5640", "load cells and rims (load+0x20, +0x40)" },
        { 0x11FBF23, "c4c17a109c2480000000", "bed's fill level (bed info+0x80)" },
        { 0x11FC25C, "c5fa109b2c140000", "tipper box's rim (+0x142C)" },
        { 0x11FC264, "c5fa108b28140000", "tipper box's floor (+0x1428)" },
    };
    constexpr std::uintptr_t sGrains = 0x4AC8, gFree = 0x300, gQueued = 0x318, sLoose = 0x1DB50;
    constexpr std::uintptr_t sMachines = 0x15760;      // {Machine** data, count}
    constexpr std::uintptr_t sContainers = 0x16710;    // {Container* data, count}
    constexpr std::uintptr_t cSize = 0x340, cLoad = 0x108;
    constexpr std::uintptr_t sMaterials = 0x31B8, mSize = 0x178;   // Material: std::string name first
    constexpr std::uintptr_t sMatCount = 0x1DB28;      // the site's volume per material: {double* data, count}
    constexpr std::uintptr_t sTippers = 0x11DD0;       // -> {Tipper** data, count}
    constexpr std::uintptr_t tContainer = 0x1674;
    constexpr std::uintptr_t vtBedInfo = 0x1D0, biHasBed = 0x120, biSize = 0x140;
    constexpr std::uintptr_t vtPosition = 30 * 8;      // void* (double* out, machine)

    struct GStr { const char* p; std::uint64_t n; };    // libstdc++ std::string: data, length

    bool Is(std::uint32_t rva, const char* hex) {
        std::size_t n = strlen(hex) / 2;
        std::uint8_t now[32];
        if (n > sizeof now || !CopyIn(reinterpret_cast<std::uintptr_t>(g_exe) + rva, now, n)) return false;
        for (std::size_t i = 0; i < n; ++i) {
            unsigned v = 0;
            sscanf_s(hex + 2 * i, "%2x", &v);
            if (now[i] != std::uint8_t(v)) return false;
        }
        return true;
    }
    std::uintptr_t Fn(int r) { return g_ready ? reinterpret_cast<std::uintptr_t>(g_exe) + kRoutines[r].rva : 0; }
    bool InExe(std::uintptr_t a) {
        const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(g_exe);
        std::int32_t pe = 0; std::uint32_t size = 0;
        if (!base || !Rd(base + 0x3C, pe) || !Rd(base + std::uintptr_t(pe) + 0x50, size)) return false;
        return a >= base && a < base + size;
    }
    // a {data, count} list of the site; false when it does not look like one
    bool List(std::uintptr_t at, std::size_t maxN, std::uintptr_t& data, std::size_t& n) {
        std::uint64_t c = 0;
        if (!Rd(at, data) || !Rd(at + 8, c) || c > maxN || (c && !data)) return false;
        n = std::size_t(c);
        return true;
    }
    std::uintptr_t ContainerLoad(std::uintptr_t s, int c) {
        std::uintptr_t d = 0; std::size_t n = 0;
        if (c < 0 || !List(s + sContainers, 4096, d, n) || std::size_t(c) >= n) return 0;
        return d + std::uintptr_t(c) * cSize + cLoad;
    }

    // the calls into the game, each alone so its fault guard holds no C++ objects
    using FillFn = double (*)(std::uintptr_t site, std::uintptr_t machine, int material, double m3);
    using AboardFn = double (*)(std::uintptr_t load);
    using CentreFn = double* (*)(double* out, std::uintptr_t m);
    using InfoFn = void* (*)(void* out, std::uintptr_t m);
    bool CallFill(std::uintptr_t fn, std::uintptr_t s, std::uintptr_t m, int mat, double m3, double* laid) {
        __try { *laid = reinterpret_cast<FillFn>(fn)(s, m, mat, m3); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    double CallAboard(std::uintptr_t fn, std::uintptr_t load) {
        __try { return reinterpret_cast<AboardFn>(fn)(load); }
        __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    }
    bool CallCentre(std::uintptr_t fn, std::uintptr_t m, double* v) {
        __try { reinterpret_cast<CentreFn>(fn)(v, m); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    bool CallInfo(std::uintptr_t fn, std::uintptr_t m, std::uint8_t* out) {
        __try { reinterpret_cast<InfoFn>(fn)(out, m); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    using GrainFn = bool (*)(std::uintptr_t grains, const float* pos, const float* vel, std::uint32_t material);
    bool CallGrain(std::uintptr_t fn, std::uintptr_t g, const float* p, const float* v, std::uint32_t mat, bool* ok) {
        __try { *ok = reinterpret_cast<GrainFn>(fn)(g, p, v, mat); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    using GroundFn = float (*)(std::uintptr_t site, float x, float z);
    bool CallGround(std::uintptr_t fn, std::uintptr_t s, float x, float z, float* y) {
        __try { *y = reinterpret_cast<GroundFn>(fn)(s, x, z); return true; }
        __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    bool IsTipper(std::uintptr_t s, std::uintptr_t m) {
        std::uintptr_t lst = 0, d = 0; std::size_t n = 0;
        if (!Rd(s + sTippers, lst) || !lst || !List(lst, 256, d, n)) return false;
        for (std::size_t i = 0; i < n; ++i) {
            std::uintptr_t t = 0;
            if (Rd(d + i * 8, t) && t == m) return true;
        }
        return false;
    }
}

// the copy sits behind a pointer the compiler cannot see through: some compilers only guard calls in a __try
static void RawCopy(void* dst, const void* src, std::size_t n) { memcpy(dst, src, n); }
static void (*volatile g_rawCopy)(void*, const void*, std::size_t) = &RawCopy;
bool CopyIn(std::uintptr_t addr, void* dst, std::size_t n) {
    if (!addr) return false;
    __try { g_rawCopy(dst, reinterpret_cast<const void*>(addr), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool Init(const std::uint8_t* exe, const char* id) {
    g_exe = exe;
    g_ready = false;
    g_grains = false;
    snprintf(g_grainStatus, sizeof g_grainStatus, "not a game build this knows");
    if (!exe) { snprintf(g_status, sizeof g_status, "the loader gave no game base: everything stays off"); return false; }
    if (!id || strcmp(id, kBuild)) {
        snprintf(g_status, sizeof g_status, "game build %s is not one this knows (%s): everything stays off", id && id[0] ? id : "?", kBuild);
        return false;
    }
    char bad[160] = "";
    int nbad = 0;
    auto add = [&](const char* what) {
        ++nbad;
        if (strlen(bad) + strlen(what) + 3 < sizeof bad) { if (bad[0]) strcat_s(bad, ", "); strcat_s(bad, what); }
    };
    for (const auto& c : kRoutines) if (!Is(c.rva, c.hex)) add(c.name);
    for (const auto& c : kFields) if (!Is(c.rva, c.hex)) add(c.name);
    int gbad = 0;
    const char* gwhat = "";
    for (const auto& c : kGrainCode) if (!Is(c.rva, c.hex)) { if (!gbad++) gwhat = c.name; }
    g_grains = gbad == 0;
    g_beds = g_grains;
    const char* bwhat = "";
    for (const auto& c : kBedCode) if (!Is(c.rva, c.hex)) { g_beds = false; bwhat = c.name; }
    if (g_grains) snprintf(g_grainStatus, sizeof g_grainStatus, "the game's grain queue is where expected, falling into beds %s%s", g_beds ? "ON" : "OFF: differs at ", bwhat);
    else snprintf(g_grainStatus, sizeof g_grainStatus, "%d place(s) differ (first: %s)", gbad, gwhat);
    if (nbad) {
        snprintf(g_status, sizeof g_status, "build %s, but %d place(s) differ (%s): everything stays off", kBuild, nbad, bad);
        return false;
    }
    g_ready = true;
    snprintf(g_status, sizeof g_status, "build %s: all %d game routines where expected", kBuild, int(R_COUNT));
    return true;
}
bool Ready() { return g_ready; }
const char* Status() { return g_status; }

std::size_t MachineCount(std::uintptr_t s) {
    std::uintptr_t d; std::size_t n;
    return g_ready && List(s + sMachines, 4096, d, n) ? n : 0;
}
std::uintptr_t Machine(std::uintptr_t s, std::size_t i) {
    std::uintptr_t d, m = 0; std::size_t n;
    if (!g_ready || !List(s + sMachines, 4096, d, n) || i >= n || !Rd(d + i * 8, m)) return 0;
    return m;
}
bool MachineName(std::uintptr_t m, char* out, std::size_t n) {
    GStr g{};
    if (!n || !Rd(m + 8, g) || !g.p || g.n == 0 || g.n > 96) return false;
    std::size_t len = std::size_t(g.n) < n - 1 ? std::size_t(g.n) : n - 1;
    if (!CopyIn(reinterpret_cast<std::uintptr_t>(g.p), out, len)) return false;
    out[len] = 0;
    return true;
}
bool MachinePos(std::uintptr_t m, V3& p) {
    // a machine's position: its vtable slot 30 on this build (the Mod Loader's posSlot for 8bc760ee0dcf). The game's
    // "centre" routine (+0x1BE01D0) is only right for a figure on foot: it gave (0, 0) for vehicles
    std::uintptr_t vt = 0, fn = 0;
    alignas(32) double v[4] = {};
    if (!g_ready || !m || !Rd(m, vt) || !InExe(vt) || !Rd(vt + vtPosition, fn) || !InExe(fn) || !CallCentre(fn, m, v)) return false;
    if (!std::isfinite(v[0]) || !std::isfinite(v[1]) || !std::isfinite(v[2])) return false;
    p = { v[0], v[1], v[2] };
    return true;
}

int MaterialIndex(std::uintptr_t s, const char* name) {
    std::uintptr_t mats = 0, vols = 0; std::size_t n = 0;
    if (!g_ready || !Rd(s + sMaterials, mats) || !mats || !List(s + sMatCount - 8, 64, vols, n)) return -1;
    for (std::size_t i = 0; i < n; ++i) {
        GStr g{}; char nm[48];
        if (!Rd(mats + i * mSize, g) || !g.p || !g.n || g.n >= sizeof nm) continue;
        if (!CopyIn(reinterpret_cast<std::uintptr_t>(g.p), nm, std::size_t(g.n))) continue;
        nm[g.n] = 0;
        if (!_stricmp(nm, name)) return int(i);
    }
    return -1;
}

// one line about a machine's bed, for the log (temporary diagnostics)
void Describe(std::uintptr_t s, std::uintptr_t m, char* out, std::size_t n) {
    std::uintptr_t vt = 0, fn = 0, d = 0; std::size_t cn = 0;
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(g_exe);
    Rd(m, vt);
    const bool vtOk = InExe(vt);
    if (vtOk) Rd(vt + vtBedInfo, fn);
    const bool lists = List(s + sContainers, 4096, d, cn);
    int has = -1, c = -1;
    if (vtOk && InExe(fn) && fn != Fn(R_NO_BED)) {
        alignas(32) std::uint8_t o[biSize + 0x40] = {};
        if (CallInfo(fn, m, o)) { has = o[biHasBed]; memcpy(&c, o, 4); }
    }
    std::int32_t tc = -1; Rd(m + tContainer, tc);
    snprintf(out, n, "vt +0x%llX, bed info +0x%llX%s, has bed %d, container %d (of %zu%s), tipper %s (its +0x1674 %d)",
             (unsigned long long)(vtOk ? vt - base : 0), (unsigned long long)(InExe(fn) ? fn - base : 0),
             fn == Fn(R_NO_BED) ? " (no bed)" : "", has, c, cn, lists ? "" : ", list unreadable", IsTipper(s, m) ? "yes" : "no", tc);
}

bool BedOf(std::uintptr_t s, std::uintptr_t m, Bed& b) {
    b = {};
    if (!g_ready || !m) return false;
    std::uintptr_t d = 0; std::size_t n = 0;
    if (!List(s + sContainers, 4096, d, n)) return false;
    if (IsTipper(s, m)) {
        std::int32_t c = -1;
        if (!Rd(m + tContainer, c) || c < 0 || std::size_t(c) >= n) return false;
        b.machine = m; b.container = c; b.kind = BedKind::Tipper;
        float rim = 0, floor = 0;
        if (Rd(m + 0x142C, rim) && Rd(m + 0x1428, floor)) b.limit = rim - ((rim - floor + 1) * 0.5f + floor);   // the game's own sum
        return true;
    }
    std::uintptr_t vt = 0, fn = 0;
    if (!Rd(m, vt) || !InExe(vt) || !Rd(vt + vtBedInfo, fn) || !InExe(fn)) return false;
    if (fn == Fn(R_NO_BED)) return false;                  // the Machine default: no bed
    alignas(32) std::uint8_t out[biSize + 0x40] = {};
    if (!CallInfo(fn, m, out) || !out[biHasBed]) return false;
    std::int32_t c = -1;
    memcpy(&c, out, sizeof c);
    if (c < 0 || std::size_t(c) >= n) return false;
    b.machine = m; b.container = c; b.kind = BedKind::Bed;
    memcpy(&b.limit, out + 0x80, sizeof b.limit);
    return true;
}
double Aboard(std::uintptr_t s, const Bed& b) {
    const std::uintptr_t fn = Fn(R_ABOARD), load = ContainerLoad(s, b.container);
    if (!fn || !load) return -1;
    return CallAboard(fn, load);
}
double FillBed(std::uintptr_t s, const Bed& b, int material, double m3, char* err, std::size_t n) {
    const std::uintptr_t fn = b.kind == BedKind::Bed ? Fn(R_FILL_BED) : b.kind == BedKind::Tipper ? Fn(R_FILL_TIPPER) : 0;
    if (!fn) { snprintf(err, n, "the game has no fill for this bed"); return -1; }
    std::uintptr_t vols = 0; std::size_t nm = 0;
    if (material < 0 || !List(s + sMatCount - 8, 64, vols, nm) || std::size_t(material) >= nm) { snprintf(err, n, "no material %d", material); return -1; }
    if (!(m3 > 0) || m3 > 20) { snprintf(err, n, "%.2f m3 is not a load", m3); return -1; }
    if (!ContainerLoad(s, b.container)) { snprintf(err, n, "container %d is not on the site's list", b.container); return -1; }
    double laid = 0;
    if (!CallFill(fn, s, b.machine, material, m3, &laid)) { snprintf(err, n, "the game faulted in the fill"); return -1; }
    if (!std::isfinite(laid) || laid < 0) laid = 0;
    snprintf(err, n, "%.3f m3 laid (container %d)", laid, b.container);
    return laid;
}

namespace {
struct Grid { std::int32_t nx, nz; float x0, z0, cx, cz; };
struct Area { float ax[3][4]; double at[3]; Grid g; std::uintptr_t load; };     // the bed's axes (x, up, z), place and grid
bool ReadArea(std::uintptr_t s, const Bed& b, Area& a) {
    std::uint8_t used = 0;
    a.load = ContainerLoad(s, b.container);
    if (!g_beds || !a.load) return false;
    const std::uintptr_t c = a.load - cLoad;
    if (!Rd(c, used) || !used || !CopyIn(c + 0x20, a.ax, sizeof a.ax) || !CopyIn(c + 0x60, a.at, sizeof a.at) || !Rd(a.load, a.g)) return false;
    const Grid& g = a.g;
    return g.nx > 0 && g.nz > 0 && g.nx <= 256 && g.nz <= 256 && g.cx > 0 && g.cz > 0 && a.ax[1][1] > 0.8f;   // a tipped bed is not loaded
}
void Local(const Area& a, double x, double y, double z, double* l) {
    const double w[3] = { x - a.at[0], y - a.at[1], z - a.at[2] };
    for (int i = 0; i < 3; ++i) l[i] = w[0] * a.ax[i][0] + w[1] * a.ax[i][1] + w[2] * a.ax[i][2];
}
bool Inside(const Grid& g, double x, double z, double m) {
    return x >= g.x0 + m && z >= g.z0 + m && x <= g.x0 + g.nx * g.cx - m && z <= g.z0 + g.nz * g.cz - m;
}
}  // namespace
bool BedsReady() { return g_beds; }
bool PointOverBed(std::uintptr_t s, const Bed& b, double x, double z) {
    Area a; double l[3];
    if (!ReadArea(s, b, a)) return false;
    Local(a, x, a.at[1], z, l);
    return Inside(a.g, l[0], l[2], 0);
}
bool StreamIntoBed(std::uintptr_t s, const Bed& b, const V3& p, const V3& v, double margin, Stream& out) {
    out = {};
    Area a; double l[3];
    if (!g_grains || !ReadArea(s, b, a)) return false;
    Local(a, p.x, p.y, p.z, l);
    const double reach = 6 + (a.g.nx * a.g.cx + a.g.nz * a.g.cz);
    if (std::fabs(l[0]) > reach || std::fabs(l[2]) > reach) return false;    // far away: no need to read its load
    std::uintptr_t cells = 0, rims = 0; std::uint64_t n = 0;
    if (!Rd(a.load + 0x20, cells) || !Rd(a.load + 0x28, n) || !Rd(a.load + 0x40, rims) || !cells || !rims ||
        n != std::uint64_t(a.g.nx) * std::uint64_t(a.g.nz)) return false;
    static float cell[256 * 256][8], rim[256 * 256];
    if (!CopyIn(cells, cell, std::size_t(n) * 32) || !CopyIn(rims, rim, std::size_t(n) * 4)) return false;
    auto height = [&](std::size_t i) { return double(cell[i][0]) + cell[i][4] + cell[i][5] + cell[i][6] + cell[i][7]; };
    const double top = b.limit;                                 // the game's fill level in this bed
    if (!std::isfinite(top)) return false;
    for (std::size_t i = 0; i < n; ++i) {
        const double lvl = std::fmin(rim[i], top), h = height(i);
        if (std::isfinite(lvl) && std::isfinite(h) && lvl > h) out.room += (lvl - h) * a.g.cx * a.g.cz;
    }
    for (double t = 0; t < 3; t += 1 / 120.0) {
        Local(a, p.x + v.x * t, p.y + v.y * t - 4.905 * t * t, p.z + v.z * t, l);
        if (l[1] > top) continue;
        if (t == 0 || !Inside(a.g, l[0], l[2], margin)) return false;   // the mouth is not above the bed, or they miss it
        const int ix = std::min(int((l[0] - a.g.x0) / a.g.cx), a.g.nx - 1), iz = std::min(int((l[2] - a.g.z0) / a.g.cz), a.g.nz - 1);
        out.fall = t;
        // a heap may stand over the fill level as far as its slope still ends inside the nearest side
        const double dx = std::fmin(l[0] - a.g.x0, a.g.x0 + a.g.nx * a.g.cx - l[0]), dz = std::fmin(l[2] - a.g.z0, a.g.z0 + a.g.nz * a.g.cz - l[2]);
        out.high = height(std::size_t(ix) * a.g.nz + iz) > top - 0.3;
        out.heaped = height(std::size_t(ix) * a.g.nz + iz) > top + std::fmin(0.6, 0.6 * std::fmin(dx, dz));
        return true;
    }
    return false;
}
bool GrainsReady() { return g_grains; }
const char* GrainStatus() { return g_grainStatus; }
int GrainsFree(std::uintptr_t s) {
    std::uint64_t freeNow = 0, queued = 0;
    if (!g_grains || !s || !Rd(s + sGrains + gFree, freeNow) || !Rd(s + sGrains + gQueued, queued)) return -1;
    if (freeNow > std::uint64_t(kGrainPool) || queued > freeNow) return -1;
    return int(freeNow - queued);
}
bool GroundY(std::uintptr_t s, double x, double z, double& y) {
    float h = 0;
    if (!g_grains || !s || !CallGround(reinterpret_cast<std::uintptr_t>(g_exe) + kGround, s, float(x), float(z), &h) || !std::isfinite(h)) return false;
    y = h;
    return true;
}
bool SpawnGrain(std::uintptr_t s, const V3& p, const V3& v, int material) {
    std::uintptr_t loose = 0; std::size_t n = 0;
    if (!g_grains || material < 0 || !List(s + sLoose, 64, loose, n) || std::size_t(material) >= n) return false;
    const float fp[4] = { float(p.x), float(p.y), float(p.z), 0 }, fv[4] = { float(v.x), float(v.y), float(v.z), 0 };
    bool taken = false;
    if (!CallGrain(reinterpret_cast<std::uintptr_t>(g_exe) + kQueueGrain, s + sGrains, fp, fv, std::uint32_t(material), &taken)) {
        g_grains = false;
        snprintf(g_grainStatus, sizeof g_grainStatus, "the game faulted in its grain queue: falling gravel is off");
        return false;
    }
    if (taken) reinterpret_cast<double*>(loose)[material] += kGrainM3;   // what the game does after its own calls
    return taken;
}
}  // namespace g8

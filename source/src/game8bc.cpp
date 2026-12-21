#include "game8bc.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace g8 {
namespace {
    const std::uint8_t* g_exe = nullptr;
    bool g_ready = false;
    char g_status[200] = "not checked yet";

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

bool CopyIn(std::uintptr_t addr, void* dst, std::size_t n) {
    if (!addr) return false;
    __try { memcpy(dst, reinterpret_cast<const void*>(addr), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool Init(const std::uint8_t* exe, const char* id) {
    g_exe = exe;
    g_ready = false;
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
}  // namespace g8

// What gravelfeeder.dll knows about Dirt Town, for game build 8bc760ee0dcf (0.2.0 public, Steam build 27535554).
//
// The bed routines are the game's own: the fills a site file's fill_m3 uses (one for anything whose "bed info" says
// it has a bed, one for a hook truck's tipper box) and the "m3 aboard" read they log. The way to call them comes from
// Dirt Town Casual (formerly Trainer Plus) by nykez, MIT licence (docs/LICENSE_TrainerPlus.txt); the addresses for
// this build were found again in dirttown.exe by the fill's log line "%s: %.2f m3 of %s laid in %s's %s ...".
// Every routine's first bytes and every instruction that carries one of the offsets below are checked once at start:
// if one differs, truck loading stays off.
#pragma once
#include <cstdint>
#include <cstddef>

namespace g8 {
    struct V3 { double x = 0, y = 0, z = 0; };

    bool Init(const std::uint8_t* exe, const char* gameId);   // false: not this build, or its code differs (all off)
    bool Ready();
    const char* Status();                                       // what Init found, for the log

    bool CopyIn(std::uintptr_t addr, void* dst, std::size_t n);
    template <class T> bool Rd(std::uintptr_t a, T& v) { return a && CopyIn(a, &v, sizeof v); }

    std::size_t MachineCount(std::uintptr_t site);
    std::uintptr_t Machine(std::uintptr_t site, std::size_t i);
    bool MachineName(std::uintptr_t m, char* out, std::size_t n);
    bool MachinePos(std::uintptr_t m, V3& p);                   // the machine's centre (the game's own routine)

    int MaterialIndex(std::uintptr_t site, const char* name);  // -1: none

    enum class BedKind { None, Bed, Tipper };
    struct Bed { std::uintptr_t machine = 0; int container = -1; BedKind kind = BedKind::None; };
    // a machine that carries a load the game can fill: anything whose bed info has a bed (haulers, the game's
    // format-2 mod trucks), or a tipper box (on its hook truck or set down)
    void Describe(std::uintptr_t site, std::uintptr_t m, char* out, std::size_t n);   // for the log
    bool BedOf(std::uintptr_t site, std::uintptr_t m, Bed& b);
    double Aboard(std::uintptr_t site, const Bed& b);           // m3 in it now, -1 unknown
    // lays m3 of the material with the game's fill (main thread only). m3 laid, -1 on failure (why in err)
    double FillBed(std::uintptr_t site, const Bed& b, int material, double m3, char* err, std::size_t n);
}

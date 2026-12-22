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
    struct Bed { std::uintptr_t machine = 0; int container = -1; BedKind kind = BedKind::None; float limit = 0; };   // limit: fill level in the bed
    // a machine that carries a load the game can fill: anything whose bed info has a bed (haulers, the game's
    // format-2 mod trucks), or a tipper box (on its hook truck or set down)
    void Describe(std::uintptr_t site, std::uintptr_t m, char* out, std::size_t n);   // for the log
    bool BedOf(std::uintptr_t site, std::uintptr_t m, Bed& b);
    double Aboard(std::uintptr_t site, const Bed& b);           // m3 in it now, -1 unknown
    // lays m3 of the material with the game's fill (main thread only). m3 laid, -1 on failure (why in err)
    double FillBed(std::uintptr_t site, const Bed& b, int material, double m3, char* err, std::size_t n);

    // Loose grains: the game's own spawn queue, the one its machines spill through (and Infinite Bucket uses). A
    // queued grain falls, collides and settles like any other. Checked on its own: when it differs, only this is off.
    constexpr double kGrainM3 = 0.00125;                        // one grain (0.1 m across); the game's own figure
    bool GrainsReady();
    // Is a bed really under the belt? Asked with the bed's own area, as the game keeps it for every bed (mod trucks too).
    bool BedsReady();
    bool PointOverBed(std::uintptr_t site, const Bed& b, double x, double z);              // straight above it
    struct Stream { double room = 0, fall = 0; bool high = false, heaped = false; };                      // m3 still free, s to fall
    // grains leaving p with speed v: do they come down inside the bed, at least margin off its sides?
    bool StreamIntoBed(std::uintptr_t site, const Bed& b, const V3& p, const V3& v, double margin, Stream& out);
    const char* GrainStatus();
    constexpr int kGrainPool = 0x80000;                         // places in the game's grain pool
    int GrainsFree(std::uintptr_t site);                        // free places in it, -1 unknown
    // the ground's height as the grains know it (the game sets a grain's y from this very routine)
    bool GroundY(std::uintptr_t site, double x, double z, double& y);
    // queues one grain (main thread, in the tick) and books its volume the way the game does. false: not taken
    bool SpawnGrain(std::uintptr_t site, const V3& pos, const V3& vel, int material);
}

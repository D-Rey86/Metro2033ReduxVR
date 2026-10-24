#pragma once
#include "NativeCameraCommandCredits.h"

// Previous-camera commands are much less frequent than current-camera
// commands. Keep their replay snapshots small, including on non-render
// threads that receive the DLL's static TLS. Capacity failure is explicit;
// an overflowing packet never publishes a partial identity.
namespace NativeCameraIdentityPackets {
using NativeCameraCredits::Credit;
using NativeCameraCredits::Command;
static const unsigned kRecords = 32;
static const unsigned kPackets = 64;
struct Replay {
    unsigned count;
    bool poisoned;
    Command records[kRecords];
    void Clear() { count = 0; poisoned = false; }
    bool FindIdentity(unsigned offset, const float *view, uint64_t epoch, Credit *out) const
    {
        if (poisoned) return false;
        for (unsigned i = 0; i < count; ++i) {
            const Command &r = records[i];
            if (r.payloadOffset != offset) continue;
            if (!r.credit.identified || r.credit.epoch != epoch ||
                !NativeCameraCredits::SameNativeView(r.credit.nativeView, view)) return false;
            *out = r.credit; return true;
        }
        return false;
    }
};
class Packets {
    struct Packet { uintptr_t address; Replay replay; } packets[kPackets];
    bool failed;
public:
    Packets() : failed(false) { memset(packets, 0, sizeof(packets)); }
    void Fail() { failed = true; }
    bool Record(uintptr_t address, unsigned offset, const Credit &credit)
    {
        if (failed) return false;
        if (!address || offset < 8 || (offset & 15) ||
            offset > NativeCameraCredits::kBufferBytes - 64) { failed = true; return false; }
        Packet *p = NULL, *free = NULL;
        for (unsigned i = 0; i < kPackets; ++i) {
            if (packets[i].address == address) { p = &packets[i]; break; }
            if (!packets[i].address && !free) free = &packets[i];
        }
        if (!p) {
            if (!free) { failed = true; return false; }
            p = free; p->address = address; p->replay.Clear();
        }
        Replay &r = p->replay;
        if (r.poisoned || r.count == kRecords || (r.count &&
            offset < r.records[r.count - 1].payloadOffset + 72)) {
            r.poisoned = true; return false;
        }
        r.records[r.count].payloadOffset = offset;
        r.records[r.count++].credit = credit;
        return true;
    }
    bool TakeReplay(uintptr_t address, Replay *out)
    {
        out->Clear();
        if (!address || failed) { out->poisoned = true; return false; }
        for (unsigned i = 0; i < kPackets; ++i) {
            Packet &p = packets[i];
            if (p.address != address) continue;
            *out = p.replay; p.address = 0;
            return !out->poisoned;
        }
        return true;
    }
};
}

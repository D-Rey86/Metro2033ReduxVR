#pragma once
#include <cstddef>
#include <cstdint>

namespace NextGenShaderIdentity {
// Exact SHEX/SHDR + input/output/patch-signature byte equality, not similarity.
// RDEF/STAT/container changes account for these identifiers. Ambiguous legacy
// programs are excluded. Used only at creation in the exact-build experiment.
inline uint64_t LegacyAlias(uint64_t hash)
{
    struct Pair { uint64_t nextgen, legacy; };
    static const Pair pairs[] = {
        { 0x150b7c7a5fd05b15ull, 0x27b24b4db2a8945bull }, // magazine icon PS
        { 0xaae0d8e5a0078ee7ull, 0x538e17087fc52dfaull }, // magazine icon VS
    };
    size_t lo = 0, hi = sizeof(pairs) / sizeof(pairs[0]);
    while (lo < hi) {
        const size_t mid = lo + (hi - lo) / 2;
        if (pairs[mid].nextgen < hash) lo = mid + 1;
        else hi = mid;
    }
    return lo < sizeof(pairs) / sizeof(pairs[0]) && pairs[lo].nextgen == hash
        ? pairs[lo].legacy : hash;
}
}

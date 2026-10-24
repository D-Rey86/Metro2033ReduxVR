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
        { 0x40c86c873551b161ull, 0xf5f5c7e1e2f0831eull }, // UI sprite VS
        { 0xaae0d8e5a0078ee7ull, 0x538e17087fc52dfaull }, // magazine icon VS
        { 0xb98cc6f874a2b3eaull, 0x9db1461c75f6d601ull }, // UI panel PS
        { 0xbb6067dd9d2f3e24ull, 0xc03e9887599690edull }, // UI panel PS
        { 0xc6a928f20796d4e0ull, 0x7b3eb7275d556b14ull }, // text VS
        { 0xf8a0bf21a5c99e06ull, 0x42e7bd30baf692e2ull }, // UI panel PS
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

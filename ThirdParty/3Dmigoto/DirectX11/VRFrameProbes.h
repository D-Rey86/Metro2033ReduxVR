#pragma once
#include <atomic>

namespace VRDiagnostics {
struct Counter {
    std::atomic<unsigned> calls{0};
    std::atomic<LONGLONG> ticks{0};
};
enum Probe { ReadMap, DepthMap, Poll, Occlusion, Twin, Primary, Shared, ProbeCount };
extern Counter probes[ProbeCount];
extern std::atomic<unsigned> draws;
extern std::atomic<bool> collecting;
inline bool Recording() { return collecting.load(std::memory_order_relaxed); }
inline LONGLONG Ticks() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}
inline void Count(Probe p, LONGLONG start) {
    probes[p].ticks.fetch_add(Ticks() - start, std::memory_order_relaxed);
    probes[p].calls.fetch_add(1, std::memory_order_relaxed);
}
void FinishRender(ID3D11DeviceContext* context);
void StartRender(ID3D11Device* device, ID3D11DeviceContext* context);
void Presented(LONGLONG start);
}

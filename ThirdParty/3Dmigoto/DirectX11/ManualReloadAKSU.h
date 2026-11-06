#pragma once
// Native AKSU mesh, shared AK skeleton/motion and exact measured attachment.
namespace ManualReloadAKSU {
constexpr unsigned BodyIndices=13494,BodyVertices=5715,SpringIndices=2418;
constexpr unsigned long long SpringFingerprint=0x4b503cbb21697297ull;
inline const float* HandleDatum(){static constexpr float m[]={1,0,0,0.0406494140625f,0,1,0,0.016845703125f,0,0,1,0.00457763671875f};return m;}
}

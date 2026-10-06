#pragma once
#include "NativeVisualMount.h"

namespace PneumaticAttachmentSpace {
// Rigid shaders bake the animated root into the instance. Retain the full
// measured local transform, including a laser housing's rotated mount.
inline bool Pin(const float parent[12], const float liveRoot[12],
    const float restRoot[12], const float component[12], float out[12]) {
    using namespace NativeVisualReplay;
    if (!out || !MountFinite(parent,12) || !MountFinite(liveRoot,12)
        || !MountFinite(restRoot,12) || !MountFinite(component,12)) return false;
    float live[12], inverse[12], rest[12], correction[12], result[12];
    MountMultiply(parent,liveRoot,live);
    if (!MountInverse(live,inverse)) return false;
    MountMultiply(parent,restRoot,rest);
    MountMultiply(rest,inverse,correction);
    MountMultiply(correction,component,result);
    if (!MountFinite(result,12)) return false;
    memcpy(out,result,sizeof(result));
    return true;
}

}

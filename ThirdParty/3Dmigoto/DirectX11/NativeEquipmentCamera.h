#pragma once
#include <array>
#include <cmath>
#include <cstring>
#include "NativeVisualMount.h"

namespace NativeVisualReplay {
// cb_main_matrices1 is reused for reflected views immediately before the
// opaque phase exits. Keep the normal scene packet for equipment only;
// native rendering and the general stereo camera cache retain their behavior.
class EquipmentCamera {
public:
    static const unsigned ByteWidth=88*sizeof(float);
    std::array<unsigned char,ByteWidth> eye0Bytes={},eye1Bytes={},eye1PSBytes={};
    float correction[12]={};
    const void* buffer=nullptr;
private:
    unsigned frame_=~0u;
    unsigned long long generation_=0;
    bool Publish(unsigned frame,unsigned long long generation,const void* source,
        bool mainPerspective,const void* native,unsigned bytes,const void* primary,
        const float* viewCorrection) {
        if(!mainPerspective||!source||!native||!primary||!viewCorrection
            ||bytes!=ByteWidth||!generation)return false;
        const float* v=static_cast<const float*>(native);
        // Planar reflection passes reverse handedness despite using a main perspective.
        const float determinant=v[0]*(v[5]*v[10]-v[6]*v[9])
            -v[1]*(v[4]*v[10]-v[6]*v[8])+v[2]*(v[4]*v[9]-v[5]*v[8]);
        if(!std::isfinite(determinant)||!(determinant>0))return false;
        for(unsigned i=0;i<12;++i)
            if(!std::isfinite(v[i])||!std::isfinite(viewCorrection[i]))return false;
        memcpy(eye0Bytes.data(),primary,ByteWidth);
        memcpy(correction,viewCorrection,sizeof(correction));
        buffer=source;frame_=frame;generation_=generation;
        return true;
    }
public:
    bool Capture(unsigned frame,unsigned long long generation,const void* source,
        bool mainPerspective,const void* native,unsigned bytes,
        const void* left,const void* right,const void* rightPS,
        const float* viewCorrection) {
        if(!right||!rightPS||!Publish(frame,generation,source,mainPerspective,native,bytes,left,viewCorrection))
            return false;
        memcpy(eye1Bytes.data(),right,ByteWidth);
        memcpy(eye1PSBytes.data(),rightPS,ByteWidth);
        return true;
    }
    // The primary route is the physical eye currently being rendered in AER.
    bool CapturePrimary(unsigned frame,unsigned long long generation,const void* source,
        bool mainPerspective,const float* native,unsigned bytes,const void* primary,
        const float* viewCorrection) {
        return Publish(frame,generation,source,mainPerspective,native,bytes,primary,viewCorrection);
    }
    bool Matches(unsigned frame,unsigned long long generation,const void* source)const {
        return source&&buffer==source&&frame_==frame&&generation&&generation_==generation;
    }
    // World props must use the same normal camera packet as their projection.
    // The general camera globals can already belong to a reflected scene pass.
    bool WorldToSubmitted(float out[12])const {
        if(!out||!buffer)return false;
        float inverse[12],view[12];
        memcpy(view,eye0Bytes.data(),sizeof(view));
        if(!MountInverse(correction,inverse))return false;
        MountMultiply(inverse,view,out);
        return MountFinite(out,12);
    }
};
}

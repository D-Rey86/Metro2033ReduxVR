#pragma once
#include <cmath>
#include <cstring>

namespace NativeVisualReplay {
// Reflect an authored model across its local YZ plane at the supplied X.
// The pivot and local forward/up vectors stay fixed. The result reverses
// winding and must be used with the matching draw or collision parity.
inline void ReflectLocalX(float m[12],float pivotX=0.f) {
    for(unsigned r=0;r<3;++r){
        m[r*4+3]+=2.f*pivotX*m[r*4];
        m[r*4]=-m[r*4];
    }
}
inline bool ReversesWinding(const float m[12]) {
    return m[0]*(m[5]*m[10]-m[6]*m[9])-m[1]*(m[4]*m[10]-m[6]*m[8])
        +m[2]*(m[4]*m[9]-m[5]*m[8])<0.f;
}
// Row-major 3x4 affine operations only. Native instance row four is material
// payload and must never enter this math. No allocation or native state writes.
inline bool MountFinite(const float* values,unsigned count) {
    if(!values)return false;
    for(unsigned i=0;i<count;++i)if(!std::isfinite(values[i]))return false;
    return true;
}
inline void MountMultiply(const float a[12],const float b[12],float out[12]) {
    float result[12];
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<4;++c)
        result[r*4+c]=a[r*4]*b[c]+a[r*4+1]*b[4+c]+a[r*4+2]*b[8+c]
            +(c==3?a[r*4+3]:0.f);
    for(unsigned i=0;i<12;++i)out[i]=result[i];
}
inline bool MountInverse(const float a[12],float out[12]) {
    if(!MountFinite(a,12)||!out)return false;
    const double determinant=double(a[0])*(double(a[5])*a[10]-double(a[6])*a[9])
        -double(a[1])*(double(a[4])*a[10]-double(a[6])*a[8])
        +double(a[2])*(double(a[4])*a[9]-double(a[5])*a[8]);
    if(!std::isfinite(determinant)||std::abs(determinant)<1e-8)return false;
    float result[12];
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){
        const unsigned r1=(c+1)%3,r2=(c+2)%3,c1=(r+1)%3,c2=(r+2)%3;
        result[r*4+c]=float((double(a[r1*4+c1])*a[r2*4+c2]
            -double(a[r1*4+c2])*a[r2*4+c1])/determinant);
    }
    for(unsigned r=0;r<3;++r)result[r*4+3]=-(result[r*4]*a[3]
        +result[r*4+1]*a[7]+result[r*4+2]*a[11]);
    if(!MountFinite(result,12))return false;
    for(unsigned i=0;i<12;++i)out[i]=result[i];
    return true;
}
// Head-centered body mount -> the SINGLE shared instance parent for both eyes.
// The existing camera CB already applies each eye's correction; inverting each
// eye independently would remove stereo. The working weapon path subtracts the
// first-eye offset BEFORE its inverse correction. VRPose's waist helper doesn't,
// so the subtraction is explicit here. Caller owns frame/generation qualification.
inline bool ComposeHeadCenteredMount(const float mount[12],const float firstCorrection[12],
    const float firstEyeOffset[3],const float anchorFromCapture[12],float out[12]) {
    if(!out||!MountFinite(mount,12)||!MountFinite(firstEyeOffset,3)
        ||!MountFinite(anchorFromCapture,12))return false;
    float inverse[12],desired[12],result[12];
    if(!MountInverse(firstCorrection,inverse))return false;
    MountMultiply(mount,anchorFromCapture,desired);
    for(unsigned r=0;r<3;++r)desired[r*4+3]-=firstEyeOffset[r];
    MountMultiply(inverse,desired,result);
    if(!MountFinite(result,12))return false;
    for(unsigned i=0;i<12;++i)out[i]=result[i];
    return true;
}

// Keep the exact acquisition pose rather than snapping to the native animated
// hand's origin. Both inputs are in the SAME tracking-space metres. Apply the
// resulting item anchor to all six parts, then use ComposeHeadCenteredMount
// after converting that anchor to head-centred game space. No native hand
// palette, calibration offset, per-part centring, or guessed Euler rotation.
inline bool TrackingItemToHead(const float trackingFromHead[12],const float trackingFromItem[12],
    float worldScale,float headFromItem[12]) {
    if(!headFromItem||!MountFinite(trackingFromItem,12)||!std::isfinite(worldScale)||worldScale<=0)return false;
    float inverse[12],result[12];
    if(!MountInverse(trackingFromHead,inverse))return false;
    MountMultiply(inverse,trackingFromItem,result);
    for(unsigned r=0;r<3;++r){
        for(unsigned c=0;c<4;++c)result[r*4+c]*=r==2?-1.f:1.f;
        result[r*4+3]*=worldScale;
    }
    if(!MountFinite(result,12))return false;
    for(unsigned i=0;i<12;++i)headFromItem[i]=result[i];
    return true;
}
// TrackingItemToHead returns a rigid pose for a controller or a joint.
// An equipment mesh also has dimensions in metres. Convert its local axes
// once so every child offset and the inverse used by contact tests agree.
inline bool TrackingModelToHead(const float head[12], const float item[12],
    float unitsPerMetre, float out[12]) {
    if (!TrackingItemToHead(head, item, unitsPerMetre, out)) return false;
    if (unitsPerMetre != 1.f)
        for (unsigned r=0; r<3; ++r)
            for (unsigned c=0; c<3; ++c) out[4*r+c] *= unitsPerMetre;
    return true;
}
class ControllerAttachment {
    float controllerFromItem_[12]={};
    unsigned long long epoch_=0;
public:
    void Reset(){epoch_=0;}
    bool Begin(const float trackingFromController[12],const float trackingFromItem[12],
        unsigned long long epoch) {
        // A failed new acquisition must never retain an older item's offset.
        Reset();
        if(!epoch||!MountFinite(trackingFromItem,12))return false;
        float inverse[12],relative[12];
        if(!MountInverse(trackingFromController,inverse))return false;
        MountMultiply(inverse,trackingFromItem,relative);
        if(!MountFinite(relative,12))return false;
        for(unsigned i=0;i<12;++i)controllerFromItem_[i]=relative[i];
        epoch_=epoch;return true;
    }
    bool Pose(const float trackingFromController[12],unsigned long long epoch,
        float trackingFromItem[12])const {
        if(!epoch_||epoch!=epoch_||!trackingFromItem||!MountFinite(trackingFromController,12))return false;
        float result[12];MountMultiply(trackingFromController,controllerFromItem_,result);
        if(!MountFinite(result,12))return false;
        for(unsigned i=0;i<12;++i)trackingFromItem[i]=result[i];
        return true;
    }
};
// Rigid child of the SAME submitted hand frame used for rendering. Retain
// the pickup pose once, then reuse one parent across every part and both eyes.
class RenderedHandAttachment {
    ControllerAttachment relative_;
    bool bound_=false,posed_=false;
    unsigned frame_=0;
    unsigned long long generation_=0;
    float parent_[12]={};
public:
    void Reset(){relative_.Reset();bound_=posed_=false;generation_=0;}
    bool Apply(unsigned frame,unsigned long long generation,bool handFresh,
        const float hand[12],float itemParent[12]) {
        if(!generation||!itemParent)return false;
        if(generation_&&generation_!=generation)Reset();
        if(posed_&&frame_==frame&&generation_==generation){
            std::memcpy(itemParent,parent_,sizeof(parent_));return true;
        }
        if(!handFresh)return false;
        if(!bound_){if(!relative_.Begin(hand,itemParent,generation))return false;bound_=true;generation_=generation;}
        if(!relative_.Pose(hand,generation,parent_))return false;
        frame_=frame;posed_=true;std::memcpy(itemParent,parent_,sizeof(parent_));return true;
    }
};
}

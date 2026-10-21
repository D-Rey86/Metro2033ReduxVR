#pragma once
#include "HandFingerPose.h"
#include <cstdint>
#include <cstring>

// Measured normal-rig bind data, separate from controller/shoulder policy and
// from a completed native pose. Decode only at asset acquisition/invalidation.
// No game-derived arrays, file access, graphics resources, or frame polling.
namespace HandArmRigData {
using HandFingerPose::Affine;
struct Rig {
    Affine jointBind[8], inverseBind[8], hingeFromTwist[4];
    Affine palmBind[2], palmFromLower[2], clavicleBind[2];
    float upperLength[2], lowerLength[2];
};
constexpr size_t FloatCount = (8+8+4+2+2+2)*12+4;
constexpr size_t ByteWidth = 104+FloatCount*4+8;
constexpr uint64_t SleeveGeometry = 0x284370619E3D2907ull;
constexpr uint64_t HandGeometry = 0x2C4CE141EDE7FAC7ull;
inline uint64_t Fingerprint(const unsigned char* bytes,size_t count){
    uint64_t h=14695981039346656037ull;
    for(size_t i=0;i<count;++i){h^=bytes[i];h*=1099511628211ull;}return h;
}
inline bool InversePair(const Affine& bind,const Affine& inverse){
    if(!HandFingerPose::Rigid(bind)||!HandFingerPose::Rigid(inverse))return false;
    const auto product=HandFingerPose::Multiply(bind,inverse);
    for(unsigned i=0;i<12;++i)
        if(std::fabs(product.m[i]-((i==0||i==5||i==10)?1.f:0.f))>0.00002f)return false;
    return true;
}
inline double Distance(const Affine& a,const Affine& b){
    const double x=double(a.m[3])-b.m[3],y=double(a.m[7])-b.m[7],z=double(a.m[11])-b.m[11];
    return std::sqrt(x*x+y*y+z*z);
}
inline bool Valid(const Rig& rig){
    for(unsigned i=0;i<8;++i)if(!InversePair(rig.jointBind[i],rig.inverseBind[i]))return false;
    for(const auto& frame:rig.hingeFromTwist)if(!HandFingerPose::Rigid(frame))return false;
    for(unsigned side=0;side<2;++side){
        if(!HandFingerPose::Rigid(rig.palmBind[side])||!HandFingerPose::Rigid(rig.palmFromLower[side])
            ||!HandFingerPose::Rigid(rig.clavicleBind[side])
            ||!std::isfinite(rig.upperLength[side])||!std::isfinite(rig.lowerLength[side])
            ||rig.upperLength[side]<=0||rig.lowerLength[side]<=0)return false;
        const auto upper=HandFingerPose::Multiply(rig.jointBind[side*4+2],rig.hingeFromTwist[side*2+1]);
        const auto lower=HandFingerPose::Multiply(rig.jointBind[side*4],rig.hingeFromTwist[side*2]);
        const auto palm=HandFingerPose::Multiply(lower,rig.palmFromLower[side]);
        if(std::fabs(Distance(upper,lower)-rig.upperLength[side])>0.00002
            ||std::fabs(Distance(lower,palm)-rig.lowerLength[side])>0.00002
            ||Distance(palm,rig.palmBind[side])>0.00002)return false;
    }
    return true;
}
// Caller supplies the source identities already verified by its asset loader.
// Failed decoding leaves the previous rig untouched; no partially ready state.
inline bool Decode(const void* source,size_t size,const unsigned char meshSHA[32],
    const unsigned char skeletonSHA[32],Rig& out){
    static_assert(sizeof(float)==4,"ARM1 requires IEEE float32");
    if(!source||size!=ByteWidth||!meshSHA||!skeletonSHA)return false;
    const auto* bytes=static_cast<const unsigned char*>(source);
    uint32_t header[5];uint64_t geometry[2],checksum=0;
    std::memcpy(header,bytes+4,sizeof(header));std::memcpy(geometry,bytes+24,sizeof(geometry));
    std::memcpy(&checksum,bytes+size-8,8);
    if(std::memcmp(bytes,"ARM1",4)||header[0]!=1||header[1]!=56||header[2]!=6576
        ||header[3]!=12132||header[4]!=FloatCount||geometry[0]!=SleeveGeometry
        ||geometry[1]!=HandGeometry||std::memcmp(bytes+40,meshSHA,32)
        ||std::memcmp(bytes+72,skeletonSHA,32)||checksum!=Fingerprint(bytes,size-8))return false;
    Rig next={};size_t offset=104;
    auto frames=[&](Affine* target,unsigned count){for(unsigned i=0;i<count;++i){
        std::memcpy(target[i].m,bytes+offset,48);offset+=48;}};
    frames(next.jointBind,8);frames(next.inverseBind,8);frames(next.hingeFromTwist,4);
    frames(next.palmBind,2);frames(next.palmFromLower,2);frames(next.clavicleBind,2);
    std::memcpy(next.upperLength,bytes+offset,8);offset+=8;
    std::memcpy(next.lowerLength,bytes+offset,8);offset+=8;
    if(offset!=size-8||!Valid(next))return false;
    out=next;return true;
}
}

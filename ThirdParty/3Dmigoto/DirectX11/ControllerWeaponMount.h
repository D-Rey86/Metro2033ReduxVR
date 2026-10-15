#pragma once
#include "ControllerHandMount.h"
#include "SharedWeaponCalibration.h"

namespace ControllerWeaponMount {
// Existing support-grab dimensions, measured forward from the actual mounted
// palm along the native viewmodel barrel. Coordinates are in game head space.
inline bool SupportContains(const float affine[12],const float nativePalm[12],
    const float point[3],float units,bool& inside) {
    if(!NativeVisualReplay::MountFinite(affine,12)||!NativeVisualReplay::MountFinite(nativePalm,12)
        ||!NativeVisualReplay::MountFinite(point,3)||!std::isfinite(units)||units<=0)return false;
    float relative[3];
    for(unsigned r=0;r<3;++r)relative[r]=point[r]-(affine[r*4]*nativePalm[3]
        +affine[r*4+1]*nativePalm[7]+affine[r*4+2]*nativePalm[11]+affine[r*4+3]);
    float local[3];
    for(unsigned c=0;c<3;++c){
        const float length=std::sqrt(affine[c]*affine[c]+affine[4+c]*affine[4+c]+affine[8+c]*affine[8+c]);
        if(!std::isfinite(length)||length<1.e-6f)return false;
        local[c]=(relative[0]*affine[c]+relative[1]*affine[4+c]+relative[2]*affine[8+c])/(length*units);
    }
    inside=local[2]>=.08f&&local[2]<=.42f&&std::fabs(local[0])<=.10f&&std::fabs(local[1])<=.10f;
    return true;
}
// The accepted hand path subtracts the first eye before cancelling the shared
// view correction. All gun pieces must use that same eye-independent parent.
inline bool InFirstEyeChart(const float headAffine[12],const float firstEye[3],float out[12]) {
    if(!out||!NativeVisualReplay::MountFinite(headAffine,12)
        ||!NativeVisualReplay::MountFinite(firstEye,3))return false;
    if(out!=headAffine)std::memcpy(out,headAffine,48);
    for(unsigned r=0;r<3;++r)out[r*4+3]-=firstEye[r];
    return true;
}
// Native view-from-palm contains the current native parent and posed palm skin.
// Mapping that anatomical chart to the same runtime palm used by empty hands
// preserves each gun's own grip without per-gun controller guesses.
inline bool FromNativePalm(const float headPalm[12],const float nativePalm[12],
    const float supportHead[9],float units,float scale,float out[12]) {
    if(!out)return false;
    float result[12];
    if(!ControllerHandMount::HeadParent(headPalm,nativePalm,units,scale,result))return false;
    if(supportHead) {
        float support[12]={supportHead[0],supportHead[1],supportHead[2],0,
            supportHead[3],supportHead[4],supportHead[5],0,
            supportHead[6],supportHead[7],supportHead[8],0};
        if(!ControllerGripPose::Rigid(support))return false;
        float rotated[12];NativeVisualReplay::MountMultiply(support,result,rotated);
        // The established two-hand constraint rotates about the primary palm.
        // Its location remains exact, including any shared local calibration.
        for(unsigned r=0;r<3;++r)rotated[r*4+3]=(r==2?-units:units)*headPalm[r*4+3]
            -rotated[r*4]*nativePalm[3]-rotated[r*4+1]*nativePalm[7]-rotated[r*4+2]*nativePalm[11];
        std::memcpy(result,rotated,sizeof(result));
    }
    if(!NativeVisualReplay::MountFinite(result,12))return false;
    std::memcpy(out,result,sizeof(result));return true;
}
// Shared local trim on a legacy pose: conjugate it through the current palm,
// then change charts once. Identity corrections leave the legacy path alone.
inline bool LocalCorrection(const float headPalm[12],const SharedWeaponCalibration::Offset& offset,
    float units,float out[12]) {
    if(!out||!ControllerGripPose::Rigid(headPalm)||!offset.Valid()
        ||!std::isfinite(units)||units<=0)return false;
    float inverse[12],adjusted[12],headCorrection[12];
    if(!NativeVisualReplay::MountInverse(headPalm,inverse)||!offset.Apply(headPalm,adjusted))return false;
    NativeVisualReplay::MountMultiply(adjusted,inverse,headCorrection);
    for(unsigned r=0;r<3;++r){
        const float row=r==2?-1.f:1.f;
        for(unsigned c=0;c<3;++c)out[r*4+c]=row*headCorrection[r*4+c]*(c==2?-1.f:1.f);
        out[r*4+3]=row*headCorrection[r*4+3]*units;
    }
    return ControllerGripPose::Rigid(out);
}
}

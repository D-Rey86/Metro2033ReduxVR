#pragma once
#include "ControllerHandMount.h"
#include "SharedWeaponCalibration.h"
#include "HandFingerPose.h"

namespace ControllerWeaponMount {
// Stereo triangulation, Dec 19, range 142158 (bare and suppressed).
// In unmounted model space, project the front dot onto the rear plane.
// Accept only a dot inside the radius set by the two rear dot centres.
inline bool RevolverIronsAligned(const float mount[12],const float palm[12],
    const float eyes[2][3]) {
    float inv[12];
    if(!NativeVisualReplay::MountInverse(mount,inv))return false;
    const float rear[3]={palm[3]-.0019f,palm[7]+.1007f,palm[11]+.033f};
    constexpr float gap=.206f,radius=.0047f;
    for(unsigned i=0;i<2;++i){
        float eye[3];
        for(unsigned j=0;j<3;++j){
            const float* r=inv+4*j;
            eye[j]=r[0]*eyes[i][0]+r[1]*eyes[i][1]+r[2]*eyes[i][2]+r[3]-rear[j];
        }
        const float depth=-eye[2];
        if(!(depth>0))continue;
        const float dx=gap*eye[0]-.0002f*depth;
        const float dy=gap*eye[1]+.0026f*depth;
        const float bound=radius*(depth+gap);
        if(dx*dx+dy*dy<=bound*bound)return true;
    }
    return false;
}

constexpr float SupportReach = .080f; // Palm-to-palm reach in tracked metres.
constexpr float DupletSupportReach = .055f; // Shared by its fore-end and reload routing.
inline bool SupportContact(const float hand[3],const float grip[3])
{
    const float x = hand[0] - grip[0], y = hand[1] - grip[1], z = hand[2] - grip[2];
    return x*x + y*y + z*z <= SupportReach*SupportReach;
}

// An alternative to reaching under the authored wrist. Use tracked metres
// independent of world scale, handedness and the selected hand mesh.
inline bool AdjacentPalms(const float support[12],const float dominant[12])
{
    const float x = support[3]-dominant[3], y = support[7]-dominant[7], z = support[11]-dominant[11];
    constexpr float reach = .12f;
    return x*x + y*y + z*z <= reach*reach;
}

inline bool SupportPoseSettled(const float first[12],const float second[12])
{
    for (unsigned i = 0; i < 12; ++i)
        if (!(std::fabs(first[i] - second[i]) <= (i % 4 == 3 ? .004f : .025f))) return false;
    return true;
}

// Remove the legacy one-hand base from the supported pose in their existing
// game chart. The legacy anchor can contain small numerical scale/shear: its
// transpose is not its inverse. Multiplying it by its transpose even with no
// support engaged leaked that distortion into the gun/right-hand parent and
// crossed the arm solver's rigid-transform gate. Inactive support is exactly
// identity. Active support contributes rotation only, never anchor distortion.
inline bool SupportRotationDelta(bool active,const float supported[9],
    const float oneHand[9],float out[9]) {
    if(!out)return false;
    if(!active){const float identity[9]={1,0,0,0,1,0,0,0,1};std::memcpy(out,identity,sizeof(identity));return true;}
    if(!supported||!oneHand)return false;
    HandFingerPose::Affine a={},b={};
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){a.m[r*4+c]=supported[r*3+c];b.m[r*4+c]=oneHand[r*3+c];}
    float inverse[12];
    if(!ControllerGripPose::Rigid(a.m)||!ControllerGripPose::Rigid(b.m)
        ||!NativeVisualReplay::MountInverse(b.m,inverse))return false;
    HandFingerPose::Affine delta={};NativeVisualReplay::MountMultiply(a.m,inverse,delta.m);
    if(!ControllerGripPose::Rigid(delta.m))return false;
    auto rotation=HandFingerPose::Rotation(delta);if(!HandFingerPose::Normalize(rotation))return false;
    const float zero[3]={};const auto rigid=HandFingerPose::Transform(rotation,zero);
    if(!HandFingerPose::Rigid(rigid))return false;
    float result[9];for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)result[r*3+c]=rigid.m[r*4+c];
    std::memcpy(out,result,sizeof(result));return true;
}
// These are deliberately different attachment contracts. Keep the complete
// named aim orientation and move its origin to the supplied anatomical/grasp
// point. A missing palm component may use an advertised grip point, never the
// tip's remote ray origin or a captured controller angle.
// Only change the draw copy for the hand. Its native palm must still
// land on the same point of the weapon, including after wall pushback.
inline void ResizeAtPalm(float m[12],float x,float y,float z,float ratio) {
    for (unsigned r=0;r<3;++r) {
        float* row=m+r*4;
        row[3]+=(1.f-ratio)*(row[0]*x+row[1]*y+row[2]*z);
        for (unsigned c=0;c<3;++c) row[c]*=ratio;
    }
}
inline bool AtGripPoint(const float headAim[12],const float headGrip[12],float out[12]) {
    if(!out||!ControllerGripPose::Rigid(headAim)||!ControllerGripPose::Rigid(headGrip))return false;
    float result[12];std::memcpy(result,headAim,48);
    for(unsigned r=0;r<3;++r)result[r*4+3]=headGrip[r*4+3];
    std::memcpy(out,result,48);return true;
}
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
// Metro authors the rested weapon barrel along native view +Z. The native
// palm supplies the grip POINT only: its rotation differs between weapons
// and animations and must never define an aiming zero. headBarrel uses the
// runtime's named aim axes (-Z forward), with its origin at the accepted
// primary palm. Both facts are independent of startup and equip orientation.
inline bool FromBarrelPose(const float headBarrel[12],const float nativePalm[12],
    const float supportHead[9],float units,float scale,float out[12],bool mirrored=false) {
    if(!out||!ControllerGripPose::Rigid(headBarrel)
        ||!NativeVisualReplay::MountFinite(nativePalm,12)
        ||!std::isfinite(units)||units<=0||!std::isfinite(scale)||scale<=0)return false;
    float result[12];
    for(unsigned r=0;r<3;++r){
        const float chart=(r==2?-units:units);
        for(unsigned c=0;c<3;++c)result[r*4+c]=chart*headBarrel[r*4+c]*(c==2?-scale:scale);
        result[r*4+3]=chart*headBarrel[r*4+3]
            -result[r*4]*nativePalm[3]-result[r*4+1]*nativePalm[7]-result[r*4+2]*nativePalm[11];
    }
    if(supportHead) {
        float support[12]={supportHead[0],supportHead[1],supportHead[2],0,
            supportHead[3],supportHead[4],supportHead[5],0,
            supportHead[6],supportHead[7],supportHead[8],0};
        if(!ControllerGripPose::Rigid(support))return false;
        float rotated[12];NativeVisualReplay::MountMultiply(support,result,rotated);
        // The established two-hand constraint rotates about the primary palm.
        // Its location remains exact, including any shared local calibration.
        for(unsigned r=0;r<3;++r)rotated[r*4+3]=(r==2?-units:units)*headBarrel[r*4+3]
            -rotated[r*4]*nativePalm[3]-rotated[r*4+1]*nativePalm[7]-rotated[r*4+2]*nativePalm[11];
        std::memcpy(result,rotated,sizeof(result));
    }
    if(mirrored)NativeVisualReplay::ReflectLocalX(result,nativePalm[3]);
    if(!NativeVisualReplay::MountFinite(result,12))return false;
    std::memcpy(out,result,sizeof(result));return true;
}
// A gun trim is aim-local, whereas a free hand is palm-local. Recover the
// anatomical grip from the one-handed mount before solving the free-hand fit.
// Use metres and exclude temporary wall pushback and support-hand rotation.
// Keep the open palm axes. Only its origin follows the one-hand weapon
// grasp, before applying the common palm edit. Never sample animated bones.
inline bool OpenPalmBase(const float palm[12],const float aim[12],
    const SharedWeaponCalibration::Offset& gun,float out[12]) {
    float barrel[12],base[12];
    if(!out||!AtGripPoint(aim,palm,barrel)||!gun.Apply(barrel,base))return false;
    std::memcpy(out,palm,sizeof(base));
    for(unsigned i:{3u,7u,11u})out[i]=base[i];
    return true;
}
// Use the weapon's one-hand grip axes, without carrying over any world
// position, support rotation, recoil or collision displacement.
inline bool MatchedOpenPalm(const float palm[12],const float aim[12],
    const float nativePalm[12],const SharedWeaponCalibration::Offset& gun,
    bool left,float target[12]) {
    if(!target)return false;
    float barrel[12],adjusted[12],mount[12];
    if(!AtGripPoint(aim,palm,barrel)||!gun.Apply(barrel,adjusted)
        ||!FromBarrelPose(adjusted,nativePalm,nullptr,1.f,1.f,mount,left))return false;
    NativeVisualReplay::MountMultiply(mount,nativePalm,target);
    // Undo the chart and hand reflections used by ControllerHandMount::HeadParent.
    for(unsigned i=8;i<12;++i)target[i]=-target[i];
    if(left)NativeVisualReplay::ReflectLocalX(target);
    return ControllerGripPose::Rigid(target);
}
inline bool EmptyHandFromGun(const float palm[12],const float aim[12],
    const float nativePalm[12],const SharedWeaponCalibration::Offset& gun,
    bool left,ControllerGripCalibration::Offset& fit) {
    float target[12];
    return MatchedOpenPalm(palm,aim,nativePalm,gun,left,target)
        &&SharedWeaponCalibration::MatchPose(palm,target,fit);
}
// Shared local trim on a legacy pose: conjugate it through the same aim frame,
// then change charts once. Identity corrections leave the legacy path alone.
inline bool PoseCorrection(const float headPalm[12],const float adjusted[12],
    float units,float out[12]) {
    if(!out||!ControllerGripPose::Rigid(headPalm)||!ControllerGripPose::Rigid(adjusted)
        ||!std::isfinite(units)||units<=0)return false;
    float inverse[12],headCorrection[12];
    if(!NativeVisualReplay::MountInverse(headPalm,inverse))return false;
    NativeVisualReplay::MountMultiply(adjusted,inverse,headCorrection);
    for(unsigned r=0;r<3;++r){
        const float row=r==2?-1.f:1.f;
        for(unsigned c=0;c<3;++c)out[r*4+c]=row*headCorrection[r*4+c]*(c==2?-1.f:1.f);
        out[r*4+3]=row*headCorrection[r*4+3]*units;
    }
    return ControllerGripPose::Rigid(out);
}
inline bool LocalCorrection(const float headPalm[12],const SharedWeaponCalibration::Offset& offset,
    float units,float out[12]) {
    float adjusted[12];
    return offset.Valid()&&offset.Apply(headPalm,adjusted)&&PoseCorrection(headPalm,adjusted,units,out);
}
}

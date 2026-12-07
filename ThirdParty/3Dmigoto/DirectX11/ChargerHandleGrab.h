#pragma once
#include "EquipmentBodyFrame.h"
#include "NativeVisualMount.h"
#include "PrologueHandContact.h"

namespace ChargerHandleGrab {
// Approved root-weighted fixed-loop component (187 original vertices).
// Source: native-charger-waist-mount-20260927/mount-audit.json; verified body
// vertices SHA256 99e467e941fa52a69bd2a792eec5223de2159271ad5f5aa01768e452ba1fe096.
// Root bounds mapped by the renderer's anchorFromRoot: (-z,-x,+y)
// about root anchor (-.139892578125,-.0091552734375,.10107421875).
// This is the handle envelope, including its opening, NOT a whole-item box.
// No controller radius, padding, guessed palm offset or per-frame mesh scan.
inline EquipmentBody::Point Minimum() { return {-.062255859375f,-.060791015625f,-.0047607421875f}; }
inline EquipmentBody::Point Maximum() { return {.06884765625f,0.f,.0047607421875f}; }
// The moving grip is the thick section of the 167 vertices weighted to
// palette rows 16–18, measured in the approved charger's packed mesh.
constexpr unsigned PumpBone = 16 * 4;
constexpr EquipmentBody::Point PumpLow{.076904296875f,-.019775390625f,-.00146484375f};
constexpr EquipmentBody::Point PumpHigh{.095947265625f,.0164794921875f,.0794677734375f};
constexpr EquipmentBody::Point PumpCenter{
    (PumpLow.x+PumpHigh.x)*.5f,(PumpLow.y+PumpHigh.y)*.5f,(PumpLow.z+PumpHigh.z)*.5f};
// The approved rest pose has the same transform for the pump and root.
constexpr EquipmentBody::Point PumpMountLow{
    .10107421875f-PumpHigh.z,-.139892578125f-PumpHigh.x,.0091552734375f+PumpLow.y};
constexpr EquipmentBody::Point PumpMountHigh{
    .10107421875f-PumpLow.z,-.139892578125f-PumpLow.x,.0091552734375f+PumpHigh.y};

inline EquipmentBody::Point PumpPoint(const float* palette,unsigned boneOffset=PumpBone)
{
    const float* bone = palette + boneOffset;
    EquipmentBody::Point result{};
    float* coordinates[] = {&result.x, &result.y, &result.z};
    for (unsigned r = 0; r < 3; ++r)
        *coordinates[r] = bone[r*4]*PumpCenter.x + bone[r*4+1]*PumpCenter.y
            + bone[r*4+2]*PumpCenter.z + bone[r*4+3];
    return result;
}

inline void PlacePumpAtPalm(float parent[12], EquipmentBody::Point pump, const float palm[12])
{
    for (unsigned r = 0; r < 3; ++r)
        parent[r*4+3] = palm[r*4+3] - parent[r*4]*pump.x
            - parent[r*4+1]*pump.y - parent[r*4+2]*pump.z;
}

// The stationary lever is the part the palm holds. The fingers point across
// it toward the moving lever. The housing is on the thumb side, with the
// free ends of the levers extending toward the little finger.
// Grip origins are expressed in the charger's mesh, shared by the one- and
// two-hand solves. The fit uses the four finger pads along the moving lever
// and the thumb and palm bracing the opposite rail through its native stroke.
constexpr EquipmentBody::Point PumpPalm{.11458399f,-.00348123f,-.03670578f};
inline void PumpGripFromRoot(const float parentFromRoot[12],bool reflected,float grip[12])
{
    using namespace NativeVisualReplay;
    // Hand submission can be mirrored. Keep the charger's geometry and
    // lettering in their original handedness in either control layout.
    const float palmSide = reflected ? 1.f : -1.f;
    const float rootFromGrip[12] = {
        .05303767f, .38527716f, .92127548f, PumpPalm.x,
        -.95327839f*palmSide, -.25522665f*palmSide, .16161579f*palmSide, PumpPalm.y,
        -.29740093f, .88680374f, -.35373976f, PumpPalm.z,
    };
    MountMultiply(parentFromRoot,rootFromGrip,grip);
}

inline bool FitPumpGrip(const float captureFromRoot[12], const float hand[12], float parent[12])
{
    using namespace NativeVisualReplay;
    if (!MountFinite(hand,12))return false;
    float captureFromGrip[12], gripFromCapture[12];
    PumpGripFromRoot(captureFromRoot,ReversesWinding(hand),captureFromGrip);
    if (!MountInverse(captureFromGrip,gripFromCapture))
        return false;
    MountMultiply(hand,gripFromCapture,parent);
    return MountFinite(parent,12);
}

// Center of the fixed loop's outer crossbar at the anchor's Z section.
// The anchor is on its outer surface, 4.94 mm from this center.
constexpr EquipmentBody::Point CarryGripCenter{0.f,-.00493513f,0.f};
constexpr EquipmentBody::Point PumpGripInAnchor{
    .10107421875f-PumpPalm.z,-.139892578125f-PumpPalm.x,.0091552734375f+PumpPalm.y};

// Extract the lever's rotation relative to the housing from the palette
// already available at the native body draw. The native recording spans
// sin(angle) = 0 .. .45702223. Translations and common parent scale cancel.
inline bool LeverStroke(const float* palette,float& stroke)
{
    const float* root=palette+37*4;
    const float* lever=palette+PumpBone;
    const float x=root[4]*root[9]-root[8]*root[5];
    const float y=root[8]*root[1]-root[0]*root[9];
    const float z=root[0]*root[5]-root[4]*root[1];
    const float determinant=x*root[2]+y*root[6]+z*root[10];
    if(std::abs(determinant)<1.e-8f)return false;
    const float normalized=(x*lever[0]+y*lever[4]+z*lever[8])/(determinant*.45702223f);
    if(!std::isfinite(normalized))return false;
    stroke=normalized<0.f?0.f:(normalized>1.f?1.f:normalized);
    return true;
}

inline void PumpFingerCurls(float stroke,float out[5])
{
    constexpr float open[5]={.68379f,.26709f,.28771f,.16435f,.01410f};
    constexpr float closed[5]={.68379f,.83547f,.92924f,1.f,.93441f};
    for(unsigned digit=0;digit<5;++digit)
        out[digit]=open[digit]+stroke*(closed[digit]-open[digit]);
}

inline void PlaceCarryGripAtPalm(float parent[12], const float captureFromAnchor[12], const float hand[12])
{
    float bar[3];
    for (unsigned r = 0; r < 3; ++r)
        bar[r] = captureFromAnchor[r*4+3] + captureFromAnchor[r*4+1]*CarryGripCenter.y;
    PlacePumpAtPalm(parent,{bar[0],bar[1],bar[2]},hand);
}

inline const float* AnchorFromRoot()
{
    static constexpr float transform[12] = {
        0, 0,-1, .10107421875f,
       -1, 0, 0,-.139892578125f,
        0, 1, 0, .0091552734375f,
    };
    return transform;
}
inline bool Contains(EquipmentBody::Point bodyHand,EquipmentBody::Point anchor) {
    if(!EquipmentBody::Finite(bodyHand)||!EquipmentBody::Finite(anchor))return false;
    const auto low=Minimum(),high=Maximum();
    return bodyHand.x>=anchor.x+low.x && bodyHand.x<=anchor.x+high.x
        && bodyHand.y>=anchor.y+low.y && bodyHand.y<=anchor.y+high.y
        && bodyHand.z>=anchor.z+low.z && bodyHand.z<=anchor.z+high.z;
}
// Tight oriented bounds of the posed native palm/fingers, clipped at the
// measured bind wrist plane. Offline: Tools/audit_hand_contact_geometry.py.
// This is a hand contact collider, NOT padding of the equipment handle target.
inline const float* ModelFromContactBox(bool prologue=false){
    if(prologue)return PrologueHandContact::ModelFromContactBox();
    static const float m[12]={.0271213651f,.992439325f,-.119702205f,.120437000f,
        .469294673f,-.118370913f,-.875071904f,-.132457665f,
        .882625029f,.0324424627f,.468956869f,.630869782f};return m;
}
inline EquipmentBody::Point ContactHalfSize(bool prologue=false){if(prologue)return PrologueHandContact::HalfSize();return {.0933529883f,.0668527393f,.0443786119f};}
inline bool AtPumpGrip(const float parentFromRoot[12],const float tracked[12],bool wasTouching,
    float fitted[12]){
    using namespace NativeVisualReplay;
    float rootFromParent[12];
    if(!MountFinite(tracked,12)||!MountInverse(parentFromRoot,rootFromParent))return false;
    float distance2=0.f;
    const float center[3]={PumpPalm.x,PumpPalm.y,PumpPalm.z};
    for(unsigned r=0;r<3;++r){
        const float* row=rootFromParent+4*r;
        const float offset=row[0]*tracked[3]+row[1]*tracked[7]+row[2]*tracked[11]+row[3]-center[r];
        distance2+=offset*offset;
    }
    const auto half=ContactHalfSize();
    const float radius=wasTouching?half.x:half.y;
    if(distance2>radius*radius)return false;
    PumpGripFromRoot(parentFromRoot,ReversesWinding(parentFromRoot)!=ReversesWinding(tracked),fitted);
    return true;
}
inline bool ContactInHandle(const float headController[12],const float controllerModel[12],
    const float headHandle[12],const float eyeOffset[3],float out[12],bool prologue=false){
    using namespace NativeVisualReplay;
    if(!MountFinite(headController,12)||!MountFinite(controllerModel,12)||!MountFinite(eyeOffset,3)||!out)return false;
    float inverse[12],model[12],box[12];if(!MountInverse(headHandle,inverse))return false;
    MountMultiply(headController,controllerModel,model);
    for(unsigned r=0;r<3;++r)model[r*4+3]+=eyeOffset[r];
    MountMultiply(model,ModelFromContactBox(prologue),box);MountMultiply(inverse,box,out);
    return MountFinite(out,12);
}
// Separating-axis test: measured handle AABB versus transformed hand box.
// All fifteen axes, no angular gate, padding or controller-origin hit test.
inline bool Intersects(const float handleFromBox[12],EquipmentBody::Point handHalf,
    EquipmentBody::Point low=Minimum(),EquipmentBody::Point high=Maximum()){
    using namespace NativeVisualReplay;
    if(!MountFinite(handleFromBox,12)||!EquipmentBody::Finite(handHalf)
        ||handHalf.x<=0||handHalf.y<=0||handHalf.z<=0)return false;
    float inverse[12];if(!MountInverse(handleFromBox,inverse))return false;
    const float half[3]={(high.x-low.x)/2,(high.y-low.y)/2,(high.z-low.z)/2};
    const float delta[3]={handleFromBox[3]-(high.x+low.x)/2,
        handleFromBox[7]-(high.y+low.y)/2,handleFromBox[11]-(high.z+low.z)/2};
    const float size[3]={handHalf.x,handHalf.y,handHalf.z};float edges[3][3];
    for(unsigned a=0;a<3;++a)for(unsigned r=0;r<3;++r)edges[a][r]=handleFromBox[r*4+a]*size[a];
    auto overlap=[&](const float axis[3]){
        double distance=0,radius=0;
        for(unsigned r=0;r<3;++r){distance+=double(axis[r])*delta[r];radius+=std::abs(double(axis[r]))*half[r];}
        for(unsigned a=0;a<3;++a){double dot=0;for(unsigned r=0;r<3;++r)dot+=double(axis[r])*edges[a][r];radius+=std::abs(dot);}
        return std::abs(distance)<=radius;
    };
    auto cross=[](const float a[3],const float b[3],float out[3]){
        for(unsigned r=0;r<3;++r)out[r]=a[(r+1)%3]*b[(r+2)%3]-a[(r+2)%3]*b[(r+1)%3];
    };
    const float axes[3][3]={{1,0,0},{0,1,0},{0,0,1}};
    for(unsigned a=0;a<3;++a){
        if(!overlap(axes[a]))return false;
        float normal[3];cross(edges[(a+1)%3],edges[(a+2)%3],normal);
        if(!overlap(normal))return false;
        for(unsigned b=0;b<3;++b){cross(edges[a],axes[b],normal);if(!overlap(normal))return false;}
    }
    return true;
}
// Pickup policy is narrower than physical overlap: an edge of the hand must
// not select this item while the contact-box centre is beside its handle.
// Use the measured box centre, not the controller origin or a fitted offset.
// Only lateral position is constrained; the entire handle and every wrist
// orientation remain eligible when the hand volume also contacts the handle.
inline bool CanGrab(const float handleFromBox[12],EquipmentBody::Point handHalf){
    if(!NativeVisualReplay::MountFinite(handleFromBox,12))return false;
    if(handleFromBox[3]<Minimum().x||handleFromBox[3]>Maximum().x)return false;
    return Intersects(handleFromBox,handHalf);
}
}

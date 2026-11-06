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

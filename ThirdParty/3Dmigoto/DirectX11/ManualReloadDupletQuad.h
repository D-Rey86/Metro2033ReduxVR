#pragma once
#include "ManualReloadDuplet.h"
// Native quad loading-hand sample1793810657950, coherent draw join2ms.
// Native shell rotations retain their measured grasp; minimum translations
// separate their actual convex surfaces. Common native finger curves fit all
// six outfit meshes, with coupled middle/ring/little curls.
// Per-shell bounds/centres integrate their own52 vertices/44 native triangles.
namespace ManualReloadDupletQuad {
using namespace NativeVisualReplay;

inline bool ModelMatches(const unsigned char* sha){
    static constexpr unsigned char expected[]={0x99,0xe0,0x29,0x1c,0x42,0xfb,0x92,0x3e,0x1e,0xfc,0xd6,0x9c,0xe7,0xff,0x7a,0xdf,0x45,0xba,0xb1,0xf2,0xd6,0xaa,0x6a,0x01,0xc1,0xdb,0x44,0x3f,0x56,0x0c,0xf8,0xf4};
    return sha&&!std::memcmp(sha,expected,32);
}
inline const float* PickupGrip(){
    // The bundles stand upright in the belt carrier. Preserve that measured
    // hand contact independently of the pose used once the shells are held.
    static constexpr float m[]={
        .919414887318f,.0176335896127f,.392893294991f,-.00601084219016f,
        .105193870960f,-.973622212481f,-.20246786449f,.140526064489f,
        -.378959494736f,-.227481874485f,.897017970479f,-.146840537103f
    };
    return m;
}
inline const float* Grip(){
    // Flip the bundle about its measured centre so the insertion ends point
    // out of the grasp. Rendering, seating and dropped shells use this pose.
    static constexpr float m[]={
        .9194148873f,-.0176335896f,-.3928932950f, .0986458727f,
        .1051938710f, .9736222125f, .2024678645f,-.1318417554f,
       -.3789594947f, .2274818745f,-.8970179705f, .0314674735f
    };
    return m;
}
inline const float* Curls(){static constexpr float c[]={0.262098903092f,0.796956055631f,0.35f,0.35f,0.35f};return c;}
inline const float* Relative(unsigned slot){static constexpr float a[4][12]={{1.f,1.22175089326e-17f,0.f,0.f,5.14032283799e-18f,1.f,-0.f,0.f,3.61117012241e-17f,-1.23794700694e-17f,1.f,0.f},{0.915661513805f,-0.242546245456f,0.320523500443f,0.00842343550175f,0.0899307355285f,0.900827229023f,0.424762368202f,-0.0474688746035f,-0.391760677099f,-0.360113531351f,0.846665084362f,0.0581607595086f},{0.940191626549f,-0.157287955284f,0.302159130573f,-0.0321881249547f,0.144769236445f,0.987423181534f,0.0635391026735f,-0.0235491637141f,-0.30835288763f,-0.0159955620766f,0.951137423515f,-0.00999241322279f},{0.926613152027f,-0.094145603478f,0.364039689302f,-0.0261779781431f,0.016863077879f,0.977579176426f,0.209892630577f,-0.0418085344136f,-0.375637888908f,-0.188350364566f,0.907425105572f,0.0219253897667f}};return slot<4?a[slot]:nullptr;}
inline const float* Centre(unsigned slot){static constexpr float a[4][3]={{-0.0199824210575f,0.0979187091482f,0.142455537802f},{-0.0199593184256f,0.144049615564f,0.142435051532f},{0.0191816502481f,0.0979064332165f,0.142657651466f},{0.0190808135675f,0.143831935045f,0.142582996094f}};return slot<4?a[slot]:nullptr;}
inline const float* Bounds(unsigned slot){static constexpr float a[4][6]={{-0.0355224609375f,0.0823974609375f,0.106567382812f,-0.00439453125f,0.113525390625f,0.179443359375f},{-0.0355224609375f,0.128540039062f,0.106567382812f,-0.00439453125f,0.15966796875f,0.179443359375f},{0.003662109375f,0.0823974609375f,0.106567382812f,0.0347900390625f,0.113525390625f,0.179809570312f},{0.0032958984375f,0.128173828125f,0.106567382812f,0.0347900390625f,0.159301757812f,0.179809570312f}};return slot<4?a[slot]:nullptr;}
inline const float* Tip(unsigned slot){static constexpr float a[4][3]={{-0.0199584960938f,0.0979614257812f,0.179443359375f},{-0.0199584960938f,0.144104003906f,0.179443359375f},{0.0192260742188f,0.0979614257812f,0.179809570312f},{0.01904296875f,0.143737792969f,0.179809570312f}};return slot<4?a[slot]:nullptr;}
inline const float* BundleBounds(unsigned mask=15){static constexpr float a[16][6]={{0.f,0.f,0.f,0.f,0.f,0.f},{-0.0355224609375f,0.0823974609375f,0.106567382812f,-0.00439453125f,0.113525390625f,0.179443359375f},{-0.024853233248f,0.111777961254f,0.0962408781052f,0.0260018967092f,0.169784143567f,0.173392087221f},{-0.0355224609375f,0.0823974609375f,0.0962408781052f,0.0260018967092f,0.169784143567f,0.179443359375f},{-0.011924084276f,0.0673400387168f,0.0790761858225f,0.0384400039911f,0.10164540261f,0.157999187708f},{-0.0355224609375f,0.0673400387168f,0.0790761858225f,0.0384400039911f,0.113525390625f,0.179443359375f},{-0.024853233248f,0.0673400387168f,0.0790761858225f,0.0384400039911f,0.169784143567f,0.173392087221f},{-0.0355224609375f,0.0673400387168f,0.0790761858225f,0.0384400039911f,0.169784143567f,0.179443359375f},{0.00212128274143f,0.106180354953f,0.0778281837702f,0.0566098839045f,0.150909379125f,0.156884938478f},{-0.0355224609375f,0.0823974609375f,0.0778281837702f,0.0566098839045f,0.150909379125f,0.179443359375f},{-0.024853233248f,0.106180354953f,0.0778281837702f,0.0566098839045f,0.169784143567f,0.173392087221f},{-0.0355224609375f,0.0823974609375f,0.0778281837702f,0.0566098839045f,0.169784143567f,0.179443359375f},{-0.011924084276f,0.0673400387168f,0.0778281837702f,0.0566098839045f,0.150909379125f,0.157999187708f},{-0.0355224609375f,0.0673400387168f,0.0778281837702f,0.0566098839045f,0.150909379125f,0.179443359375f},{-0.024853233248f,0.0673400387168f,0.0778281837702f,0.0566098839045f,0.169784143567f,0.173392087221f},{-0.0355224609375f,0.0673400387168f,0.0778281837702f,0.0566098839045f,0.169784143567f,0.179443359375f}};return mask&&mask<16?a[mask]:nullptr;}
inline const float* Inertia(unsigned slot){static constexpr float a[4][3]={{0.000183410884087f,0.000685049415315f,0.000685553575484f},{0.000183077381656f,0.000684725897835f,0.000685305484295f},{0.000183775637502f,0.000690927226348f,0.000690995341392f},{0.000183182165121f,0.000690615586444f,0.00069096965846f}};return slot<4?a[slot]:nullptr;}
inline const float* Axes(unsigned slot){static constexpr float a[4][9]={{-0.000732022042688f,-0.000461508912376f,0.999999625577f,0.483893802134f,-0.87512672556f,-4.9657872415e-05f,0.87512642081f,0.483893584602f,0.000863933355584f},{-3.11352520276e-06f,-0.000860760681087f,0.999999629541f,-0.03116966399f,0.999513737787f,0.000860245396844f,-0.999514107973f,-0.0311696497645f,-2.99416324184e-05f},{-0.00142581016122f,-0.00084803493463f,0.99999862395f,0.139874760406f,-0.990168996416f,-0.000640263926498f,0.99016817686f,0.139873655036f,0.00153041169972f},{-4.45580660604e-05f,0.00149715696855f,0.999998878267f,0.06046068926f,0.998169464477f,-0.00149172403147f,-0.998170578142f,0.0604605549709f,-0.000134995643187f}};return slot<4?a[slot]:nullptr;}
inline unsigned SupplyMask(unsigned reserve){return ManualReloadBreakAction::QuadShells(ManualReloadBreakAction::QuadLive((std::min)(reserve,4u)));}
constexpr float SupplyMouth=96*3.f/8192,SupplyExposed=.025f;
inline void Supply(float scale,float out[12]){
    const auto* b=BundleBounds();
    const float m[]={scale,0,0,-(b[0]+b[3])*.5f*scale,0,0,scale,(SupplyMouth+SupplyExposed-b[5])*scale,
        0,-scale,0,(b[1]+b[4])*.5f*scale};std::memcpy(out,m,48);
}
inline unsigned NextSlot(unsigned rounds){static constexpr unsigned slots[]={2,3,0,1};return rounds<4?slots[rounds]:4;}
inline bool AttachmentDelta(const float root[12],const float gunFromAttachment[12],const float movement[12],float out[12]){
    float inverseRoot[12],inverseAttachment[12],moving[12],delta[12];
    if(!out||!MountFinite(movement,12)||!MountInverse(root,inverseRoot)||!MountInverse(gunFromAttachment,inverseAttachment))return false;
    MountMultiply(root,movement,moving);MountMultiply(moving,inverseRoot,delta);MountMultiply(inverseAttachment,delta,moving);MountMultiply(moving,gunFromAttachment,out);return MountFinite(out,12);
}
inline bool AttachmentDelta(const float root[12],const float gunFromAttachment[12],float angle,float out[12]){
    float movement[12];return ManualReloadBreakAction::Hinge(angle,movement)&&AttachmentDelta(root,gunFromAttachment,movement,out);
}
inline bool SeatNear(const float receiver[12],float angle,const float held[12],unsigned rounds,bool bundle,unsigned slots,float* squared=nullptr){
    if(squared)*squared=(std::numeric_limits<float>::infinity)();const unsigned slot=NextSlot(rounds);
    if(slot>=4||!(slots&(1u<<slot))||!MountFinite(receiver,12)||!MountFinite(held,12))return false;
    float unit[12],hinge[12],barrel[12];
    if(bundle)MountMultiply(held,Relative(slot),unit);else std::memcpy(unit,held,48);
    if(!ManualReloadBreakAction::Hinge(angle,hinge))return false;MountMultiply(receiver,hinge,barrel);
    const auto* bounds=Bounds(slot);const auto* tip=Tip(bundle?slot:0);
    const float socket[]={(bounds[0]+bounds[3])*.5f,(bounds[1]+bounds[4])*.5f,bounds[2]};
    float distance=0,a=0,b=0,dot=0;
    for(unsigned r=0;r<3;++r){float target=barrel[r*4+3],point=unit[r*4+3];for(unsigned c=0;c<3;++c){target+=barrel[r*4+c]*socket[c];point+=unit[r*4+c]*tip[c];}
        distance+=(point-target)*(point-target);a+=barrel[r*4+2]*barrel[r*4+2];b+=unit[r*4+2]*unit[r*4+2];dot+=barrel[r*4+2]*unit[r*4+2];}
    // A bundle must still withdraw past the original capture radius between
    // barrel pairs. Apply the loose-round assist only to an individual shell.
    const float radiusSquared = bundle ? .0036f : ManualReload::LooseRoundSeatRadiusSquared;
    const bool withinCapture=a>0&&b>0&&distance<=radiusSquared*a&&dot>=.5f*std::sqrt(a*b);if(withinCapture&&squared)*squared=distance/a;return withinCapture;
}
inline bool Palette(unsigned slots,bool bundle,float* out,unsigned count){
    if(!out||count<100||!slots||(slots&~15u))return false;
    std::memset(out+4,0,(count-4)*sizeof(float));
    if(!bundle){static constexpr float identity[]={1,0,0,0,0,1,0,0,0,0,1,0};std::memcpy(out+4,identity,48);}
    else for(unsigned slot=0;slot<4;++slot)if(slots&(1u<<slot))std::memcpy(out+4+slot*12,Relative(slot),48);
    return true;
}
}

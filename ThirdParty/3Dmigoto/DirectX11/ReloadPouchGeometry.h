#pragma once
#include "ManualReloadHelsing.h"
#include "ManualReloadHellbreath.h"
#include "ManualReloadFlame.h"
#include "ManualReloadExtendedKalash.h"
#include "ManualReloadTikhar.h"
#include "ManualReloadVSV.h"
#include "NativeVisualMount.h"
#include "ManualReloadAbzats.h"
#include "ManualReloadDupletQuad.h"

// A canvas sleeve around the measured Kalash magazine. The mount is the
// magazine's palm contact, shared by BODY calibration, rendering and pickup.
namespace ReloadPouchGeometry {
constexpr unsigned VertexCount=258,IndexCount=1728;
constexpr float HalfWidth=188*3.f/8192,HalfDepth=57*3.f/8192,Bottom=-238*3.f/8192,Mouth=96*3.f/8192;
inline void DupletQuadCanvas(float scale,float out[12]){
    static_assert(Mouth==ManualReloadDupletQuad::SupplyMouth,"Shared calibrated pouch mouth");
    const auto* b=ManualReloadDupletQuad::BundleBounds();const float x=(b[3]-b[0]+.01f)/(2*HalfWidth),z=(b[4]-b[1]+.01f)/(2*HalfDepth);
    const float y=(b[5]-b[2]+.01f-ManualReloadDupletQuad::SupplyExposed)/(Mouth-Bottom);
    const float m[]={x*scale,0,0,0,0,y*scale,0,Mouth*(1-y)*scale,0,0,z*scale,0};std::memcpy(out,m,48);
}
inline void HelsingCanvas(float scale,float out[12]){
    const auto* b=ManualReloadHelsing::ShellBounds();const float x=(b[3]-b[0]+.01f)/(2*HalfWidth),z=(b[4]-b[1]+.01f)/(2*HalfDepth);
    const float y=(b[5]-b[2]+.01f-.03f)/(Mouth-Bottom);const float m[]={x*scale,0,0,0,0,y*scale,0,Bottom*(1-y)*scale,0,0,z*scale,0};std::memcpy(out,m,48);
}
inline void FlameCanvas(float scale,float out[12]){
    const auto* b=ManualReloadFlame::ShellBounds();const float x=(b[3]-b[0]+.01f)/(2*HalfWidth),z=(b[4]-b[1]+.01f)/(2*HalfDepth);
    // Keep the calibrated mouth at the waist and expose the canister's shoulder.
    const float y=(b[5]-b[2]+.01f-.03f)/(Mouth-Bottom);const float m[]={x*scale,0,0,0,0,y*scale,0,Mouth*(1-y)*scale,0,0,z*scale,0};std::memcpy(out,m,48);
}
inline void HellbreathCanvas(float scale,float out[12]){
    const auto* b=ManualReloadHellbreath::ShellBounds();const float x=(b[3]-b[0]+.01f)/(2*HalfWidth),z=(b[4]-b[1]+.01f)/(2*HalfDepth);
    const float y=(b[5]-b[2]+.01f-.03f)/(Mouth-Bottom);const float m[]={x*scale,0,0,0,0,y*scale,0,Bottom*(1-y)*scale,0,0,z*scale,0};std::memcpy(out,m,48);
}
inline void TikharCanvas(float scale,float out[12]){
    const auto* b=ManualReloadTikhar::ShellBounds();const float x=(b[3]-b[0]+.01f)/(2*HalfWidth),z=(b[4]-b[1]+.01f)/(2*HalfDepth);
    const float y=(b[5]-b[2]+.01f-.03f)/(Mouth-Bottom);const float m[]={x*scale,0,0,0,0,y*scale,0,Bottom*(1-y)*scale,0,0,z*scale,0};std::memcpy(out,m,48);
}
inline void VSVCanvas(float scale,float out[12]){
    const auto* b=ManualReloadVSV::ShellBounds();
    const float x=(b[5]-b[2]+.01f)/(2*HalfWidth),z=(b[3]-b[0]+.01f)/(2*HalfDepth);
    // Keep the measured box1cm above the floor and3cm above the open mouth.
    // The shorter native magazine must not disappear inside the Kalash sleeve.
    const float y=(b[4]-b[1]+.01f-.03f)/(Mouth-Bottom);
    const float m[]={x*scale,0,0,0,0,y*scale,0,Bottom*(1-y)*scale,0,0,z*scale,0};
    std::memcpy(out,m,48);
}
inline void ExtendedCanvas(float scale,float out[12]){
    const auto* b=ManualReloadExtendedKalash::ShellBounds();const float x=(b[5]-b[2]+.01f)/(2*HalfWidth),z=(b[3]-b[0]+.01f)/(2*HalfDepth);
    const float y=(b[4]-b[1]+.01f-.03f)/(Mouth-Bottom);const float m[]={x*scale,0,0,0,0,y*scale,0,Mouth*(1-y)*scale,0,0,z*scale,0};std::memcpy(out,m,48);
}
inline void Magazine(float scale,float out[12],bool strip=false,bool bullpup=false,bool beltBox=false,bool vsv=false,bool tikhar=false,bool helsing=false,bool hellbreath=false,bool flame=false,bool extended=false){
    if(extended){const auto* b=ManualReloadExtendedKalash::ShellBounds();const float m[]={0,0,scale,-(b[2]+b[5])*.5f*scale,0,scale,0,(Mouth+.03f-b[4])*scale,-scale,0,0,(b[0]+b[3])*.5f*scale};std::memcpy(out,m,48);return;}
    if(helsing){const auto* b=ManualReloadHelsing::ShellBounds();const float m[]={scale,0,0,-(b[0]+b[3])*.5f*scale,0,0,scale,(Bottom+.01f-b[2])*scale,0,-scale,0,(b[1]+b[4])*.5f*scale};std::memcpy(out,m,48);return;}
    if(flame){const auto* b=ManualReloadFlame::ShellBounds();const float m[]={scale,0,0,-(b[0]+b[3])*.5f*scale,0,0,scale,(Mouth+.03f-b[5])*scale,0,-scale,0,(b[1]+b[4])*.5f*scale};std::memcpy(out,m,48);return;}
    if(hellbreath){const auto* b=ManualReloadHellbreath::ShellBounds();const float m[]={scale,0,0,-(b[0]+b[3])*.5f*scale,0,0,scale,(Bottom+.01f-b[2])*scale,0,-scale,0,(b[1]+b[4])*.5f*scale};std::memcpy(out,m,48);return;}
    if(tikhar){const auto* b=ManualReloadTikhar::ShellBounds();const float m[]={scale,0,0,-(b[0]+b[3])*.5f*scale,0,0,scale,(Bottom+.01f-b[2])*scale,0,-scale,0,(b[1]+b[4])*.5f*scale};std::memcpy(out,m,48);return;}
    if(vsv){const auto* b=ManualReloadVSV::ShellBounds();const float m[]={0,0,scale,-(b[2]+b[5])*.5f*scale,0,scale,0,(Bottom+.01f-b[1])*scale,-scale,0,0,(b[0]+b[3])*.5f*scale};std::memcpy(out,m,48);return;}
    if(beltBox){const auto* b=ManualReloadAbzats::BoxBounds();const float m[]={scale,0,0,-(b[0]+b[3])*.5f*scale,0,scale,0,(Bottom+.01f-b[1])*scale,0,0,scale,-(b[2]+b[5])*.5f*scale};std::memcpy(out,m,48);return;}
    if(bullpup){const float m[]={scale,0,0,0,0,0,scale,.1732177734375f*scale,0,-scale,0,.02984619140625f*scale};std::memcpy(out,m,48);return;}
    if(strip){
        // Native X (the long strip) stands vertically; the measured cartridge
        // envelope fits the existing sleeve width/depth. Match its established
        // floor clearance and leave the insertion end above the open mouth.
        const float m[12]={0,0,scale,-.101806640625f*scale,
            scale,0,0,.0865625f*scale,0,scale,0,-.00494384765625f*scale};
        std::memcpy(out,m,sizeof(m));return;
    }
    // Turn the broad side across the waist; keep the measured grasp at origin.
    const float m[12]={0,0,scale,-.035f*scale,0,scale,0,.11f*scale,-scale,0,0,0};
    std::memcpy(out,m,sizeof(m));
}
}

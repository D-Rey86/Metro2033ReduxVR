#pragma once
#include "ManualReloadHelsing.h"
#include "ManualReloadHellbreath.h"
#include "ManualReloadFlame.h"
#include "ManualReloadExtendedKalash.h"
#include "ManualReloadTikhar.h"
#include "ManualReloadVSV.h"
#include "NativeVisualMount.h"
#include "ManualReloadAbzats.h"
#include "ManualReloadRevolver.h"
#include "ManualReloadDupletQuad.h"
#include "ReloadPouchReserve.h"
#include <limits>

// A canvas sleeve around the measured Kalash magazine. The mount is the
// magazine's palm contact, shared by BODY calibration, rendering and pickup.
namespace ReloadPouchGeometry {
constexpr unsigned VertexCount=258,IndexCount=1728;
constexpr float HalfWidth=188*3.f/8192,HalfDepth=57*3.f/8192,Bottom=-238*3.f/8192,Mouth=96*3.f/8192;
inline void TransformedBounds(const float transform[12], const float bounds[12], float lo[3], float hi[3])
{
    for (unsigned axis = 0; axis < 3; ++axis) {
        lo[axis] = std::numeric_limits<float>::infinity();
        hi[axis] = -lo[axis];
        for (unsigned section = 0; section < 2; ++section) {
            const float* b = bounds + 6 * section;
            float low = transform[axis*4+3], high = low;
            for (unsigned dim = 0; dim < 3; ++dim) {
                const float a = transform[axis*4+dim] * b[dim];
                const float z = transform[axis*4+dim] * b[dim+3];
                low += (std::min)(a,z);
                high += (std::max)(a,z);
            }
            lo[axis] = (std::min)(lo[axis],low);
            hi[axis] = (std::max)(hi[axis],high);
        }
    }
}
inline void TurnContentsAcrossDepth(float transform[12])
{
    // Rotate about the open mouth's up axis so thin magazine edges can sit side by side.
    for (unsigned column = 0; column < 4; ++column) {
        const float x = transform[column];
        transform[column] = transform[8 + column];
        transform[8 + column] = -x;
    }
}
inline void Sleeve(float width, float depth, float lip, float floor, float x, float z, float out[12])
{
    const float heightScale = (lip - floor) / (Mouth - Bottom);
    const float canvas[] = {width / (2 * HalfWidth), 0, 0, x,
        0, heightScale, 0, lip - Mouth * heightScale,
        0, 0, depth / (2 * HalfDepth), z};
    std::memcpy(out, canvas, sizeof(canvas));
}
inline float Exposed(float height, bool loose) { return height * (loose ? .45f : .30f); }

inline void CarrierRound(float scale, bool bullet, bool shambler, bool bigun, float out[12])
{
    ManualReloadLoose::Supply(bullet,scale,out,shambler,bigun);
    // Roll the native cartridge over to expose its brass base.
    for(unsigned column=0;column<3;++column){out[4+column]=-out[4+column];out[8+column]=-out[8+column];}
}

inline void CentreAtSlot(float x, float y, float z, float lip, const float lo[3], const float hi[3],
    bool loose, float out[12])
{
    out[3] += x - .5f*(lo[0]+hi[0]);
    out[7] += lip+y+Exposed(hi[1]-lo[1],loose)-hi[1];
    out[11] += z - .5f*(lo[2]+hi[2]);
}
inline void RoundBounds(bool bullet, bool shambler, bool bigun, float out[12])
{
    const float revolver[] = {-.00732421875f,.09375f,-.02490234375f,.005859375f,.1065673828125f,.0230712890625f};
    const float* bounds = bigun ? ManualReloadBigun::ShellBounds() : shambler ? ManualReloadShambler::ShellBounds()
        : bullet ? revolver : ManualReloadDupletQuad::Bounds(0);
    std::memcpy(out,bounds,6*sizeof(float));
    std::memcpy(out+6,bounds,6*sizeof(float));
}
inline void CarrierRoundBounds(const float transform[12], float scale, bool bullet, bool shambler, bool bigun,
    float lo[3], float hi[3])
{
    if (bigun) {
        // Bounds of the 146 native shell vertices in the upright carrier chart.
        // Rotating the diagonal weapon-space AABB made the pocket four times as deep.
        constexpr float low[] = {-.01556396f,-.06515625f,-.01553701f};
        constexpr float high[] = {.01556396f,.02858909f,.01553701f};
        for (unsigned axis=0;axis<3;++axis) {
            // The measured bounds include the rolled translation. CarrierRound
            // rolls only the basis, retaining the original supply translation.
            const float originCorrection=axis ? 2.f*transform[axis*4+3] : 0.f;
            lo[axis]=low[axis]*scale+originCorrection;
            hi[axis]=high[axis]*scale+originCorrection;
        }
        return;
    }
    float bounds[12];
    RoundBounds(bullet,shambler,false,bounds);
    TransformedBounds(transform,bounds,lo,hi);
}
inline ReloadPouchReserve::Carrier CarrierFor(const float lo[3], const float hi[3], float scale, bool loose, bool bigun=false)
{
    auto carrier=ReloadPouchReserve::Arrange(hi[0]-lo[0],hi[2]-lo[2],hi[1]-lo[1],scale,loose);
    if(bigun&&carrier.Slots()){
        // Keep full-size rounds and use a compact row instead of three tiers.
        carrier.columns=(std::min)(carrier.columns,4u);
        carrier.rows=1;
        carrier.drop=carrier.step=0.f;
    }
    return carrier;
}

inline void FirstSlot(const ReloadPouchReserve::Carrier& carrier, float scale, const float lo[3],
    const float hi[3], bool loose, float out[12])
{
    float x,y,z;
    carrier.Slot(0,x,y,z);
    CentreAtSlot(x,y,z,Mouth*scale,lo,hi,loose,out);
}
inline void GrabVolume(const float mount[12], const ReloadPouchReserve::Carrier& carrier,
    float scale, const float lo[3], const float hi[3], bool loose, ReloadPouchReserve::GrabVolume& out)
{
    out.valid = false;
    if (!carrier.Slots())
        return;
    std::memcpy(out.mount, mount, sizeof(out.mount));
    // The rendered columns are centered as a group. Include the brass or
    // magazine tops, the lowest stepped sleeve, and the outer canvas pocket.
    const float lip = Mouth * scale, clearance = .003f * scale;
    const float height = hi[1] - lo[1], depth = hi[2] - lo[2];
    const float exposed = Exposed(height, loose);
    const float halfWidth = .5f * carrier.spacing * carrier.columns + clearance;
    const float halfDepth = .5f * depth + 2 * clearance;
    out.low[0] = -halfWidth;
    out.high[0] = halfWidth;
    out.low[1] = lip + exposed - height - 3 * clearance - (carrier.rows - 1) * carrier.drop;
    out.high[1] = lip + exposed;
    out.low[2] = -halfDepth;
    out.high[2] = halfDepth + (carrier.rows - 1) * carrier.step;
    out.valid = true;
}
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
inline void CarrierMagazine(float scale,float out[12],bool strip,bool bullpup,bool beltBox,bool vsv,
    bool tikhar,bool helsing,bool hellbreath,bool flame,bool extended)
{
    Magazine(scale,out,strip,bullpup,beltBox,vsv,tikhar,helsing,hellbreath,flame,extended);
    if(!beltBox&&!helsing&&!tikhar&&!hellbreath&&!flame)TurnContentsAcrossDepth(out);
}
}

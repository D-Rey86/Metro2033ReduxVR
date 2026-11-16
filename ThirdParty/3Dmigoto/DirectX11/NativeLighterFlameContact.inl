#if defined(METRO_PHYSICAL_THROWABLES)
#include "LighterFlameGeometry.h"
namespace NativeLighterFlameContact {
// One observed native cb_particles. Capture its normal CPU upload; do not
// stage/read back a GPU resource or replace another particle system's cache.
static ID3D11Buffer* source=nullptr;
static ID3D11DeviceContext1* context=nullptr;
static void* mapped=nullptr;
static float parameters[28]={};
static bool valid=false;
static void Clear(){if(source)source->Release();source=nullptr;context=nullptr;mapped=nullptr;valid=false;}
static void Map(ID3D11DeviceContext1* ctx,ID3D11Resource* resource,UINT subresource,D3D11_MAP type,void* data){
    if(resource!=source||ctx!=context||subresource)return;
    valid=false;mapped=(type==D3D11_MAP_WRITE_DISCARD||type==D3D11_MAP_WRITE_NO_OVERWRITE)?data:nullptr;
}
static void Unmap(ID3D11DeviceContext1* ctx,ID3D11Resource* resource,UINT subresource){
    if(resource!=source||ctx!=context||subresource||!mapped)return;
    std::memcpy(parameters,mapped,sizeof(parameters));mapped=nullptr;valid=true;
}
static bool Observe(ID3D11DeviceContext1* ctx){
    ID3D11Buffer* bound=sBoundVSCB[10];
    if(!bound)return false;
    if(bound!=source||ctx!=context){
        D3D11_BUFFER_DESC desc={};bound->GetDesc(&desc);
        if(desc.ByteWidth!=sizeof(parameters)||desc.Usage!=D3D11_USAGE_DYNAMIC)return false;
        Clear();source=bound;source->AddRef();context=ctx;return false;
    }
    return valid;
}
static bool CanReparent(ID3D11DeviceContext1* ctx,UINT64 pixelShader,const float* currentLighter){
    if(!Observe(ctx))return false;
    if(LighterFlameGeometry::RenderProfile(parameters,pixelShader))return true;
    return currentLighter&&LighterFlameGeometry::SmokeProfile(parameters,pixelShader)
        &&LighterFlameGeometry::MatchesSmokeEmitter(sLastObjectW,G->vrCachedView3x4,
            G->vrViewCorrection3x4,currentLighter);
}
static void Publish(ID3D11DeviceContext1* ctx,UINT firstInstance,unsigned variant,
    const float desiredEye[3],const float inverseProjection[16],float scale){
    if(!Observe(ctx)||!LighterFlameGeometry::Profile(parameters)||sIAStrides[1]!=64)return;
    const auto eye=sClipPlaneSnapshots.find(sBoundVSCB[4]);
    if(eye==sClipPlaneSnapshots.end()||!eye->second.valid||eye->second.bytes<12)return;
    const UINT64 offset=UINT64(sIAOffsets[1])+UINT64(firstInstance)*64;
    if(offset>UINT_MAX-64)return;
    const unsigned char* instance=ViewDynamicShadowRange(sIAVertexBuffers[1],UINT(offset),64);
    // sLastObjectWV is overwritten while preparing the second eye. Recover
    // the exact current eye-zero WV from the existing completed CB0 snapshot
    // and the inverse projection already used by this draw's GS.
    const auto& matrices=sTrackedVRSlots[0];
    if(sBoundVSCB[0]!=matrices.buffer||matrices.eye0Bytes.size()<208)return;
    float wvp[16],wv[12]={},quad[4][3];
    std::memcpy(wvp,matrices.eye0Bytes.data()+144,sizeof(wvp));
    for(unsigned r=0;r<3;++r)for(unsigned col=0;col<4;++col)
        for(unsigned k=0;k<4;++k)wv[r*4+col]+=inverseProjection[r*4+k]*wvp[k*4+col];
    if(instance&&LighterFlameGeometry::Quad(instance,parameters,eye->second.values,
        wv,desiredEye,scale,quad))VRPose::PublishLighterIgnitionQuad(quad,variant);
}
}
#endif

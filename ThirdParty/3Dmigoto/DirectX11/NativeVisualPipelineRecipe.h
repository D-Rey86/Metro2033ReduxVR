#pragma once
#include "NativeVisualReplayState.h"
#include <d3d11_3.h>
#include <cstdio>
#include <type_traits>

namespace NativeVisualReplay {
// Development export of immutable D3D11 state, NOT a runtime-ready asset. No
// pointers/COM identities, render targets, current camera or lighting serialized.
// Exact native defaults are preserved as null flags, not guessed descriptors.
// Binary format is versioned for this SDK/Windows ABI and rejects size mismatch.
struct PipelineRecipe {
    UINT magic=0x31525043,version=1,bytes=0,slot=0,frame=0;
    UINT rasterPresent=0,blendPresent=0,depthPresent=0,samplerPresent=0;
    D3D11_RASTERIZER_DESC raster={};
    D3D11_BLEND_DESC blend={};
    D3D11_DEPTH_STENCIL_DESC depth={};
    float blendFactor[4]={};
    UINT sampleMask=0,stencilRef=0;
    D3D11_SAMPLER_DESC samplers[16]={};
    UINT samplerMask=0;
};
static_assert(std::is_trivially_copyable<PipelineRecipe>::value,"recipe must not own objects");
// A base descriptor cannot represent logic operations, forced sample counts or
// conservative rasterization. Reject those explicitly instead of losing fields.
inline bool BasePipelineOnly(ID3D11DeviceContext* context) {
    if(!context||context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return false;
    ComPtr<ID3D11RasterizerState>r;context->RSGetState(r.GetAddressOf());
    if(r){
        ComPtr<ID3D11RasterizerState2>r2;
        HRESULT hr=r.As(&r2);
        if(SUCCEEDED(hr)){D3D11_RASTERIZER_DESC2 d={};r2->GetDesc2(&d);
            if(d.ForcedSampleCount||d.ConservativeRaster!=D3D11_CONSERVATIVE_RASTERIZATION_MODE_OFF)return false;}
        else if(hr!=E_NOINTERFACE)return false;
        ComPtr<ID3D11RasterizerState1>r1;hr=r.As(&r1);
        if(SUCCEEDED(hr)){D3D11_RASTERIZER_DESC1 d={};r1->GetDesc1(&d);if(d.ForcedSampleCount)return false;}
        else if(hr!=E_NOINTERFACE)return false;
    }
    ComPtr<ID3D11BlendState>b;context->OMGetBlendState(b.GetAddressOf(),nullptr,nullptr);
    if(b){ComPtr<ID3D11BlendState1>b1;const HRESULT hr=b.As(&b1);
        if(SUCCEEDED(hr)){D3D11_BLEND_DESC1 d={};b1->GetDesc1(&d);
            for(const auto&t:d.RenderTarget)if(t.LogicOpEnable)return false;}
        else if(hr!=E_NOINTERFACE)return false;
    }
    return true;
}
inline bool CapturePipelineRecipe(ID3D11DeviceContext* context,UINT slot,UINT frame,
    UINT samplerMask,PipelineRecipe* output) {
    if(!context||!output||slot>=6||samplerMask>>16
        ||context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE||!BasePipelineOnly(context))return false;
    PipelineRecipe recipe;recipe.bytes=sizeof(recipe);recipe.slot=slot;
    recipe.frame=frame;recipe.samplerMask=samplerMask;
    ComPtr<ID3D11RasterizerState> raster;context->RSGetState(raster.GetAddressOf());
    if(raster){recipe.rasterPresent=1;raster->GetDesc(&recipe.raster);}
    ComPtr<ID3D11BlendState> blend;
    context->OMGetBlendState(blend.GetAddressOf(),recipe.blendFactor,&recipe.sampleMask);
    if(blend){recipe.blendPresent=1;blend->GetDesc(&recipe.blend);}
    ComPtr<ID3D11DepthStencilState> depth;
    context->OMGetDepthStencilState(depth.GetAddressOf(),&recipe.stencilRef);
    if(depth){recipe.depthPresent=1;depth->GetDesc(&recipe.depth);}
    for(UINT i=0;i<16;++i)if(samplerMask&(1u<<i)){
        ComPtr<ID3D11SamplerState> sampler;context->PSGetSamplers(i,1,sampler.GetAddressOf());
        if(sampler){recipe.samplerPresent|=1u<<i;sampler->GetDesc(&recipe.samplers[i]);}
    }
    *output=recipe;return true;
}
inline bool ValidPipelineRecipe(const PipelineRecipe& recipe) {
    return recipe.magic==0x31525043&&recipe.version==1&&recipe.bytes==sizeof(recipe)
        &&recipe.slot<6&&recipe.rasterPresent<=1&&recipe.blendPresent<=1
        &&recipe.depthPresent<=1&&!(recipe.samplerMask>>16)
        &&!(recipe.samplerPresent&~recipe.samplerMask);
}
// Export is cold, opt-in and called once per native pass. New files only; never
// overwrite another acquisition silently. A partial set is not a complete pack.
inline bool WritePipelineRecipe(const wchar_t* path,const PipelineRecipe& recipe) {
    if(!path||!ValidPipelineRecipe(recipe))return false;
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;
    const bool ok=WriteFile(file,&recipe,sizeof(recipe),&written,nullptr)&&written==sizeof(recipe);
    const bool closed=CloseHandle(file)!=FALSE;return ok&&closed;
}
}

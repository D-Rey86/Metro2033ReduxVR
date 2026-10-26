#pragma once
#include "NativeVisualReplayState.h"
#include "NativeVisualLiveConstant.h"
#include "NativeVisualGeometry.h"
#include <array>
#include <cmath>

namespace NativeVisualReplay {
// Metro's 64-byte instance is THREE affine rows plus a material payload row.
// It is not a homogeneous 4x4 matrix. A generic 4x4 multiply feeds material
// values into the rotation/translation and corrupts both placement and shading.
inline void ReparentInstance(const float parent[12], const float native[16], float out[16]) {
    float result[16];
    for (unsigned r=0;r<3;++r) for(unsigned c=0;c<4;++c)
        result[r*4+c]=parent[r*4]*native[c]+parent[r*4+1]*native[4+c]
            +parent[r*4+2]*native[8+c]+(c==3?parent[r*4+3]:0.0f);
    for(unsigned i=12;i<16;++i) result[i]=native[i];
    for(unsigned i=0;i<16;++i) out[i]=result[i];
}

// A caller must derive these masks from the actual shader bindings/reflection.
// Unused stale game bindings are deliberately NOT copied into the asset.
struct PassSpec {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    // Native Next-Gen current/previous transforms plus opaque metadata.
    // The accepted Legacy layout remains the default, including its ABI in
    // ordinary builds. Callers must identify the shader/input layout first.
    UINT instanceBytes=64;
#endif
    UINT vsConstants = 0, psConstants = 0;
    UINT liveVSConstants = 0, livePSConstants = 0;
    UINT dsConstants=0,liveDSConstants=0,dsMaterialTextures=0,dsSamplers=0;
    bool preserveTessellation=false;
    UINT materialTextures = 0, liveTextures = 0, samplers = 0;
    UINT indexCount = 0, startIndex = 0, startInstance = 0;
    INT baseVertex = 0;
    UINT outputCount = 0;
    // Opaque proven render-phase identity, NOT just the number of outputs.
    unsigned phase = 0;
};
struct ConstantWrite {
    const void* bytes = nullptr; UINT size = 0;
    // Mutually exclusive with bytes. Borrowed read-only for this synchronous draw.
    const LiveConstant* gpu = nullptr;
};
struct MaterialInput {
    ID3D11ShaderResourceView* view = nullptr;
    // Caller increments this on a proven in-place resource write. Pointer
    // identity alone cannot detect UpdateSubresource/Copy/Map content changes.
    unsigned long long revision = 0;
};
// Acquisition-only inputs for an approved repaired mesh/canonical frozen pose.
// Never bind these into the interrupted game state. Capture clones them into
// private buffers; the caller may release them after acquisition.
struct CaptureOverrides {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    // Explicit authored geometry only. Immutable buffers may be retained by
    // several material passes; mutable native/ring buffers are always cloned.
    bool retainImmutableGeometry = false;
#endif
    ID3D11Buffer* vertices = nullptr;
    ID3D11Buffer* indices = nullptr;
    UINT stride = 0;
    DXGI_FORMAT indexFormat = DXGI_FORMAT_UNKNOWN;
    ID3D11Buffer* vsConstants[14] = {};
    ID3D11Buffer* psConstants[14] = {};
};
struct EyeBindings {
    unsigned frame = 0;
    unsigned long long generation = 0;
    unsigned phase = 0;
    UINT outputCount = 0;
    ID3D11RenderTargetView* outputs[8] = {};
    ID3D11DepthStencilView* depth = nullptr;
    D3D11_VIEWPORT viewport = {};
    bool remapForegroundDepth = false;
    D3D11_RECT scissor = {};
    ID3D11ShaderResourceView* liveTextures[16] = {};
    ConstantWrite vsConstants[14], psConstants[14],dsConstants[14];
    const float* instance = nullptr; // Legacy64; temporal callers explicitly declare112
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    UINT instanceBytes=64; // declared payload extent, checked before either eye
#endif
};

// A restricted VS/PS triangle-list pass, matching the measured charger passes.
// Geometry/CB snapshots are privately owned. Current outputs and scene inputs
// must be supplied separately for each eye. Unsupported pipelines fail closed.
class Pass {
    State state_;
    PassSpec spec_;
    std::array<ComPtr<ID3D11Buffer>,14> vsCB_, psCB_,dsCB_;
    std::array<UINT,14> vsSize_ = {}, psSize_ = {},dsSize_={};
    std::array<bool,14> vsWhole_ = {}, psWhole_ = {},dsWhole_={};
    ComPtr<ID3D11Buffer> instance_;
    ComPtr<ID3D11Device1> device_;
    ComPtr<ID3D11DeviceContext1> captureContext_;
    ComPtr<ID3D11PixelShader> foregroundPS_, originalPS_;
    ComPtr<ID3D11Buffer> foregroundCB_;
    float foregroundMapping_[2]={};
    bool foregroundMappingValid_=false;
    std::array<ComPtr<ID3D11ShaderResourceView>,16> materialSources_;
    std::array<unsigned long long,16> materialRevisions_ = {};
    std::array<ComPtr<ID3D11Buffer>,14> sharedVSSources_,sharedPSSources_,sharedDSSources_;
    std::array<ComPtr<ID3D11ShaderResourceView>,16> materialViews_,dsViews_,dsSources_;
    bool ready_ = false;
    bool attempted_ = false;
    Geometry geometry_;

    static HRESULT Material(ID3D11Device1* device, ID3D11DeviceContext1* context,
        ID3D11ShaderResourceView* source, ComPtr<ID3D11ShaderResourceView>& result) {
        if (!source) return E_INVALIDARG;
        ComPtr<ID3D11Device> owner,canonicalDevice;source->GetDevice(owner.GetAddressOf());
        if(FAILED(device->QueryInterface(IID_PPV_ARGS(canonicalDevice.GetAddressOf())))
            || owner.Get()!=canonicalDevice.Get())return E_INVALIDARG;
        D3D11_SHADER_RESOURCE_VIEW_DESC view = {}; source->GetDesc(&view);
        if (view.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D) return E_NOTIMPL;
        ComPtr<ID3D11Resource> resource; source->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> texture;
        if (FAILED(resource.As(&texture))) return E_INVALIDARG;
        D3D11_TEXTURE2D_DESC d = {}; texture->GetDesc(&d);
        // Scene render targets/depth/UAVs cannot be frozen as static materials.
        if (d.BindFlags != D3D11_BIND_SHADER_RESOURCE || d.ArraySize != 1
            || d.SampleDesc.Count != 1 || d.MiscFlags || !d.MipLevels
            || d.Width > 4096 || d.Height > 4096) return E_NOTIMPL;
        d.Usage = D3D11_USAGE_DEFAULT; d.CPUAccessFlags = 0;
        ComPtr<ID3D11Texture2D> copy;
        HRESULT hr = device->CreateTexture2D(&d,nullptr,copy.GetAddressOf());
        if (FAILED(hr)) return hr;
        context->CopyResource(copy.Get(),texture.Get());
        return device->CreateShaderResourceView(copy.Get(),&view,result.GetAddressOf());
    }
    bool ValidEye(const EyeBindings& eye) const {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(eye.instanceBytes!=spec_.instanceBytes)return false;
#endif
        if(eye.remapForegroundDepth&&(!foregroundPS_||!foregroundCB_
            ||!std::isfinite(eye.viewport.MinDepth)||!std::isfinite(eye.viewport.MaxDepth)
            ||eye.viewport.MinDepth<0||eye.viewport.MaxDepth>1
            ||eye.viewport.MaxDepth<=eye.viewport.MinDepth))return false;
        if (!ready_ || eye.phase != spec_.phase || eye.outputCount != spec_.outputCount
            || !eye.instance || eye.viewport.Width <= 0 || eye.viewport.Height <= 0)
            return false;
        for (UINT i=0;i<eye.outputCount;++i) if (!eye.outputs[i]) return false;
        for (UINT i=0;i<16;++i)
            if ((spec_.liveTextures & (1u<<i)) && !eye.liveTextures[i]) return false;
        for (UINT i=0;i<14;++i) {
            const auto& v=eye.vsConstants[i];const auto& p=eye.psConstants[i];const auto& d=eye.dsConstants[i];
            if((d.bytes&&d.gpu)||bool(d.bytes||d.gpu)!=bool(spec_.liveDSConstants&(1u<<i)))return false;
            if(d.bytes&&(!dsCB_[i]||d.size!=dsSize_[i]))return false;
            if(d.gpu&&(!dsWhole_[i]||!d.gpu->Matches(device_.Get(),dsSize_[i],eye.frame,eye.generation)))return false;
            if((v.bytes&&v.gpu)||(p.bytes&&p.gpu))return false;
            if (bool(v.bytes||v.gpu) != bool(spec_.liveVSConstants & (1u<<i))) return false;
            if (bool(p.bytes||p.gpu) != bool(spec_.livePSConstants & (1u<<i))) return false;
            if(v.gpu&&(!vsWhole_[i]||!v.gpu->Matches(device_.Get(),vsSize_[i],eye.frame,eye.generation)))return false;
            if(p.gpu&&(!psWhole_[i]||!p.gpu->Matches(device_.Get(),psSize_[i],eye.frame,eye.generation)))return false;
            if (eye.vsConstants[i].bytes && (!vsCB_[i] || eye.vsConstants[i].size!=vsSize_[i])) return false;
            if (eye.psConstants[i].bytes && (!psCB_[i] || eye.psConstants[i].size!=psSize_[i])) return false;
        }
        return true;
    }
public:
    Pass() = default;
    Pass(const Pass&) = delete;
    Pass& operator=(const Pass&) = delete;

    HRESULT Capture(ID3D11Device1* device,ID3D11DeviceContext1* context,const PassSpec& spec,
        const CaptureOverrides* overrides = nullptr) {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(spec.instanceBytes!=64&&spec.instanceBytes!=112)return E_INVALIDARG;
#endif
        if (!device || !context || attempted_ || !spec.phase || !spec.indexCount
            || !spec.outputCount || spec.outputCount>8
            || (spec.vsConstants|spec.psConstants|spec.dsConstants)>>14
            || (spec.materialTextures|spec.liveTextures|spec.samplers|spec.dsMaterialTextures|spec.dsSamplers)>>16
            || (spec.materialTextures & spec.liveTextures)
            || (spec.liveVSConstants & ~spec.vsConstants)
            || (spec.livePSConstants & ~spec.psConstants)
            || (spec.liveDSConstants & ~spec.dsConstants)
            || (!spec.preserveTessellation&&(spec.dsConstants||spec.dsMaterialTextures||spec.dsSamplers))
            || spec.startInstance != 0) return E_INVALIDARG;
        if (context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE) return E_INVALIDARG;
        ComPtr<ID3D11Device> contextDevice,canonicalDevice;context->GetDevice(contextDevice.GetAddressOf());
        if(FAILED(device->QueryInterface(IID_PPV_ARGS(canonicalDevice.GetAddressOf())))
            || contextDevice.Get()!=canonicalDevice.Get())return E_INVALIDARG;
        if(overrides) {
            const bool geometry=overrides->vertices || overrides->indices || overrides->stride
                || overrides->indexFormat!=DXGI_FORMAT_UNKNOWN;
            if(geometry && (!overrides->vertices || !overrides->indices || !overrides->stride
                || (overrides->indexFormat!=DXGI_FORMAT_R16_UINT && overrides->indexFormat!=DXGI_FORMAT_R32_UINT)
                || spec.startIndex || spec.baseVertex))return E_INVALIDARG;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
            if(overrides->retainImmutableGeometry&&!geometry)return E_INVALIDARG;
#endif
            for(UINT i=0;i<14;++i)
                if((overrides->vsConstants[i] && !(spec.vsConstants & (1u<<i)))
                    || (overrides->psConstants[i] && !(spec.psConstants & (1u<<i))))return E_INVALIDARG;
        }
        attempted_=true; // failures require a new pass; never reuse partial acquisition
        ComPtr<ID3D11HullShader> hs; ComPtr<ID3D11DomainShader> ds;
        ComPtr<ID3D11GeometryShader> gs;
        context->HSGetShader(hs.GetAddressOf(),nullptr,nullptr);
        context->DSGetShader(ds.GetAddressOf(),nullptr,nullptr);
        context->GSGetShader(gs.GetAddressOf(),nullptr,nullptr);

        if(gs||(!spec.preserveTessellation&&(hs||ds))||(spec.preserveTessellation&&(!hs||!ds)))return E_NOTIMPL;
        D3D11_PRIMITIVE_TOPOLOGY topology;
        context->IAGetPrimitiveTopology(&topology);

        const auto expected=spec.preserveTessellation?D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST:D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        if(topology!=expected)return E_NOTIMPL;
        ComPtr<ID3D11VertexShader> vs; ComPtr<ID3D11PixelShader> ps;
        UINT classes=0; context->VSGetShader(vs.GetAddressOf(),nullptr,&classes);
        if (!vs || classes) return E_NOTIMPL;
        context->PSGetShader(ps.GetAddressOf(),nullptr,&classes);
        if (!ps || classes) return E_NOTIMPL;
        ComPtr<ID3D11InputLayout> layout; context->IAGetInputLayout(layout.GetAddressOf());
        ComPtr<ID3D11Buffer> vb, ib;
        UINT stride=0,offset=0,ibOffset=0; DXGI_FORMAT format;
        if(overrides && overrides->vertices) {
            vb=overrides->vertices;ib=overrides->indices;
            stride=overrides->stride;format=overrides->indexFormat;
        } else {
            context->IAGetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&offset);
            context->IAGetIndexBuffer(ib.GetAddressOf(),&format,&ibOffset);
        }
        if (!vb || !ib || !stride || (format!=DXGI_FORMAT_R16_UINT && format!=DXGI_FORMAT_R32_UINT)) return E_NOTIMPL;
        D3D11_BUFFER_DESC ibDesc={},vbDesc={};ib->GetDesc(&ibDesc);vb->GetDesc(&vbDesc);
        const unsigned long long indexEnd=static_cast<unsigned long long>(ibOffset)
            +(static_cast<unsigned long long>(spec.startIndex)+spec.indexCount)
            *(format==DXGI_FORMAT_R16_UINT?2u:4u);
        if(indexEnd>ibDesc.ByteWidth || offset>=vbDesc.ByteWidth
            || stride>vbDesc.ByteWidth-offset
            || !(vbDesc.BindFlags & D3D11_BIND_VERTEX_BUFFER)
            || !(ibDesc.BindFlags & D3D11_BIND_INDEX_BUFFER))return E_INVALIDARG;

        ComPtr<ID3D11Buffer> ownVB,ownIB;
        HRESULT hr=S_OK;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(overrides&&overrides->retainImmutableGeometry){
            ComPtr<ID3D11Device> vertexOwner,indexOwner;
            vb->GetDevice(vertexOwner.GetAddressOf());ib->GetDevice(indexOwner.GetAddressOf());
            if(vertexOwner.Get()!=canonicalDevice.Get()||indexOwner.Get()!=canonicalDevice.Get()
                ||vbDesc.Usage!=D3D11_USAGE_IMMUTABLE||ibDesc.Usage!=D3D11_USAGE_IMMUTABLE
                ||vbDesc.CPUAccessFlags||ibDesc.CPUAccessFlags||vbDesc.MiscFlags||ibDesc.MiscFlags
                ||vbDesc.BindFlags!=D3D11_BIND_VERTEX_BUFFER||ibDesc.BindFlags!=D3D11_BIND_INDEX_BUFFER)
                return E_INVALIDARG;
            ownVB=vb;ownIB=ib;
        }else
#endif
        {
            hr=CloneInputBuffer(device,context,vb.Get(),ownVB); if(FAILED(hr))return hr;
            hr=CloneInputBuffer(device,context,ib.Get(),ownIB); if(FAILED(hr))return hr;
        }
        D3D11_BUFFER_DESC instanceDesc={}; instanceDesc.ByteWidth=64;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        instanceDesc.ByteWidth=spec.instanceBytes;
#endif
        instanceDesc.BindFlags=D3D11_BIND_VERTEX_BUFFER; instanceDesc.Usage=D3D11_USAGE_DEFAULT;
        hr=device->CreateBuffer(&instanceDesc,nullptr,instance_.GetAddressOf()); if(FAILED(hr))return hr;

        std::array<UINT,14> vsFirst={},vsCount={},psFirst={},psCount={},dsFirst={},dsCount={};
        for(UINT i=0;i<14;++i)if(spec.dsConstants&(1u<<i)){
            ComPtr<ID3D11Buffer> b;context->DSGetConstantBuffers1(i,1,b.GetAddressOf(),&dsFirst[i],&dsCount[i]);
            if(!b)return E_INVALIDARG;D3D11_BUFFER_DESC desc{};b->GetDesc(&desc);
            hr=CloneInputBuffer(device,context,b.Get(),dsCB_[i]);if(FAILED(hr))return hr;
            dsSize_[i]=desc.ByteWidth;dsWhole_[i]=dsFirst[i]==0&&dsCount[i]>=desc.ByteWidth/16;
        }
        for(UINT i=0;i<14;++i) {
            if(spec.vsConstants & (1u<<i)) {
                ComPtr<ID3D11Buffer> b;
                if(overrides && overrides->vsConstants[i])b=overrides->vsConstants[i];
                else context->VSGetConstantBuffers1(i,1,b.GetAddressOf(),&vsFirst[i],&vsCount[i]);
                if(!b)return E_INVALIDARG;
                D3D11_BUFFER_DESC sourceDesc={};b->GetDesc(&sourceDesc);
                if(!(sourceDesc.BindFlags & D3D11_BIND_CONSTANT_BUFFER))return E_INVALIDARG;
                hr=CloneInputBuffer(device,context,b.Get(),vsCB_[i]); if(FAILED(hr))return hr;
                D3D11_BUFFER_DESC d={}; b->GetDesc(&d); vsSize_[i]=d.ByteWidth;
                vsWhole_[i]=vsFirst[i]==0&&vsCount[i]>=d.ByteWidth/16;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
                if(spec.instanceBytes==112&&i==5)sharedVSSources_[i]=b;
#endif
            }
            if(spec.psConstants & (1u<<i)) {
                ComPtr<ID3D11Buffer> b;
                if(overrides && overrides->psConstants[i])b=overrides->psConstants[i];
                else context->PSGetConstantBuffers1(i,1,b.GetAddressOf(),&psFirst[i],&psCount[i]);
                if(!b)return E_INVALIDARG;
                D3D11_BUFFER_DESC sourceDesc={};b->GetDesc(&sourceDesc);
                if(!(sourceDesc.BindFlags & D3D11_BIND_CONSTANT_BUFFER))return E_INVALIDARG;
                hr=CloneInputBuffer(device,context,b.Get(),psCB_[i]); if(FAILED(hr))return hr;
                D3D11_BUFFER_DESC d={}; b->GetDesc(&d); psSize_[i]=d.ByteWidth;
                psWhole_[i]=psFirst[i]==0&&psCount[i]>=d.ByteWidth/16;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
                if(spec.instanceBytes==112&&i==5)sharedPSSources_[i]=b;
#endif
            }
        }
        std::array<ComPtr<ID3D11ShaderResourceView>,16> textures,sources;
        std::array<ComPtr<ID3D11SamplerState>,16> samplers;
        for(UINT i=0;i<16;++i) {
            if(spec.materialTextures & (1u<<i)) {
                ComPtr<ID3D11ShaderResourceView> srv; context->PSGetShaderResources(i,1,srv.GetAddressOf());
                hr=Material(device,context,srv.Get(),textures[i]); if(FAILED(hr))return hr;
                sources[i]=srv;
            }
            if(spec.samplers & (1u<<i)) context->PSGetSamplers(i,1,samplers[i].GetAddressOf());
        }

        std::array<ComPtr<ID3D11ShaderResourceView>,16> domainTextures,domainSources;
        std::array<ComPtr<ID3D11SamplerState>,16> domainSamplers;
        for(UINT i=0;i<16;++i){
            if(spec.dsMaterialTextures&(1u<<i)){
                ComPtr<ID3D11ShaderResourceView> source;context->DSGetShaderResources(i,1,source.GetAddressOf());
                if(!source)return E_INVALIDARG;bool shared=false;
                for(UINT psSlot=0;psSlot<16;++psSlot)if(textures[psSlot]&&sources[psSlot].Get()==source.Get()){domainTextures[i]=textures[psSlot];shared=true;break;}
                if(!shared){hr=Material(device,context,source.Get(),domainTextures[i]);if(FAILED(hr))return hr;}domainSources[i]=source;
            }
            if(spec.dsSamplers&(1u<<i))context->DSGetSamplers(i,1,domainSamplers[i].GetAddressOf());
        }
        ComPtr<ID3D11RasterizerState> raster; context->RSGetState(raster.GetAddressOf());
        ComPtr<ID3D11BlendState> blend; float factor[4]; UINT mask;
        context->OMGetBlendState(blend.GetAddressOf(),factor,&mask);
        ComPtr<ID3D11DepthStencilState> depth; UINT stencil;
        context->OMGetDepthStencilState(depth.GetAddressOf(),&stencil);
        hr=state_.Create(device); if(FAILED(hr))return hr;
        {
            Scope populate(context,state_); if(!populate.Active())return E_FAIL;
            context->IASetInputLayout(layout.Get()); context->IASetPrimitiveTopology(topology);
            ID3D11Buffer* b=ownVB.Get(); context->IASetVertexBuffers(0,1,&b,&stride,&offset);
            context->IASetIndexBuffer(ownIB.Get(),format,ibOffset);
            b=instance_.Get(); UINT instanceStride=64,zero=0;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
            instanceStride=spec.instanceBytes;
#endif
            context->IASetVertexBuffers(1,1,&b,&instanceStride,&zero);
            context->VSSetShader(vs.Get(),nullptr,0); context->PSSetShader(ps.Get(),nullptr,0);
            if(spec.preserveTessellation){context->HSSetShader(hs.Get(),nullptr,0);context->DSSetShader(ds.Get(),nullptr,0);}
            for(UINT i=0;i<14;++i)if(dsCB_[i]){auto* domainCB=dsCB_[i].Get();context->DSSetConstantBuffers1(i,1,&domainCB,&dsFirst[i],&dsCount[i]);}
            for(UINT i=0;i<16;++i){
                if(domainTextures[i]){auto* v=domainTextures[i].Get();context->DSSetShaderResources(i,1,&v);}
                if(domainSamplers[i]){auto* v=domainSamplers[i].Get();context->DSSetSamplers(i,1,&v);}
            }
            for(UINT i=0;i<14;++i) {
                if(vsCB_[i]) {
                    b=vsCB_[i].Get();
                    if(overrides && overrides->vsConstants[i])context->VSSetConstantBuffers(i,1,&b);
                    else context->VSSetConstantBuffers1(i,1,&b,&vsFirst[i],&vsCount[i]);
                }
                if(psCB_[i]) {
                    b=psCB_[i].Get();
                    if(overrides && overrides->psConstants[i])context->PSSetConstantBuffers(i,1,&b);
                    else context->PSSetConstantBuffers1(i,1,&b,&psFirst[i],&psCount[i]);
                }
            }
            for(UINT i=0;i<16;++i) {
                if(textures[i]) { ID3D11ShaderResourceView* srv=textures[i].Get(); context->PSSetShaderResources(i,1,&srv); }
                if(samplers[i]) { ID3D11SamplerState* sampler=samplers[i].Get(); context->PSSetSamplers(i,1,&sampler); }
            }
            context->RSSetState(raster.Get()); context->OMSetBlendState(blend.Get(),factor,mask);
            context->OMSetDepthStencilState(depth.Get(),stencil);
        }
        materialSources_=std::move(sources);materialViews_=std::move(textures);dsSources_=std::move(domainSources);dsViews_=std::move(domainTextures);device_=device;captureContext_=context;
        geometry_.vertices=ownVB;geometry_.indices=ownIB;geometry_.instance=instance_;
        geometry_.stride=stride;geometry_.offset=offset;geometry_.indexOffset=ibOffset;geometry_.format=format;
        geometry_.count=spec.indexCount;geometry_.start=spec.startIndex;geometry_.base=spec.baseVertex;
        geometry_.mask=spec.vsConstants&~spec.liveVSConstants;
        for(unsigned i=0;i<14;++i)if(geometry_.mask&(1u<<i))geometry_.constants[i]=vsCB_[i];
        spec_=spec; ready_=true; return S_OK;
    }
    const Geometry* NativeGeometry(ID3D11DeviceContext1*c)const {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        // Geometry::Submit is the accepted Legacy64 native-draw adapter.
        // A temporal pass must use its qualified stereo replay instead.
        if(spec_.instanceBytes!=64)return nullptr;
#endif
        for(unsigned i=0;i<14;++i)if((geometry_.mask&(1u<<i))&&!vsWhole_[i])return nullptr;
        return ready_&&c==captureContext_.Get()&&geometry_.Ready()?&geometry_:nullptr;
    }
    // Call only for an identified native pass/material update, never an
    // arbitrary currently bound texture set. Stage ALL changes before
    // publishing; failure leaves the last complete material set intact.
    // S_FALSE: unchanged identities/revisions, no texture allocation or copy.
    // No geometry, constants, samplers or caller bindings are changed here.
    HRESULT RefreshMaterials(ID3D11Device1* device,ID3D11DeviceContext1* context,
        const MaterialInput (&inputs)[16]) {
        if(!ready_ || !device || device!=device_.Get() || !context
            || context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return E_INVALIDARG;
        ComPtr<ID3D11Device> owner,canonicalDevice;context->GetDevice(owner.GetAddressOf());
        if(FAILED(device->QueryInterface(IID_PPV_ARGS(canonicalDevice.GetAddressOf())))
            || owner.Get()!=canonicalDevice.Get())return E_INVALIDARG;
        UINT changed=0;
        for(UINT i=0;i<16;++i){
            if(!(spec_.materialTextures&(1u<<i))) {
                if(inputs[i].view || inputs[i].revision)return E_INVALIDARG;
                continue;
            }
            if(!inputs[i].view)return E_INVALIDARG;
            const bool same=inputs[i].view==materialSources_[i].Get();
            if(same && inputs[i].revision<materialRevisions_[i])return E_INVALIDARG;
            if(!same || inputs[i].revision!=materialRevisions_[i])changed|=1u<<i;
        }
        if(!changed)return S_FALSE;
        std::array<ComPtr<ID3D11ShaderResourceView>,16> pending;
        for(UINT i=0;i<16;++i)if(changed&(1u<<i)){
            HRESULT hr=Material(device,context,inputs[i].view,pending[i]);
            if(FAILED(hr))return hr;
        }
        {
            Scope publish(context,state_);if(!publish.Active())return E_FAIL;
            for(UINT i=0;i<16;++i)if(changed&(1u<<i)){
                ID3D11ShaderResourceView* view=pending[i].Get();
                context->PSSetShaderResources(i,1,&view);
            }
        }
        for(UINT i=0;i<16;++i)if(changed&(1u<<i)){
            materialSources_[i]=inputs[i].view;materialViews_[i]=pending[i];materialRevisions_[i]=inputs[i].revision;
        }
        return S_OK;
    }
    // Update one private, non-eye-dependent VS input once for BOTH eyes.
    // Caller validates source identity/freshness and supplies the entire buffer.
    // No binding/state changes, allocation, native-buffer mutation or readback.
    bool UploadSharedVSConstant(ID3D11DeviceContext1* context,UINT slot,const void* bytes,UINT size) {
        if(!ready_ || !context || context!=captureContext_.Get() || slot>=14 || !bytes
            || !(spec_.vsConstants&(1u<<slot)) || (spec_.liveVSConstants&(1u<<slot))
            || !vsCB_[slot] || size!=vsSize_[slot])return false;
        context->UpdateSubresource(vsCB_[slot].Get(),0,nullptr,bytes,0,0);
        return true;
    }
    // Deferred native passes snapshot current material constants into already
    // owned buffers. Descriptor/device checks run only when source changes.
    bool CopySharedConstant(ID3D11DeviceContext1* context,unsigned stage,UINT slot,ID3D11Buffer* source) {
        if(stage>2)return false;const bool vertex=stage==1,domain=stage==2;
        if(!ready_||context!=captureContext_.Get()||!source||slot>=14)return false;
        const auto mask=domain?spec_.dsConstants:vertex?spec_.vsConstants:spec_.psConstants;
        const auto live=domain?spec_.liveDSConstants:vertex?spec_.liveVSConstants:spec_.livePSConstants;
        auto& destination=domain?dsCB_[slot]:vertex?vsCB_[slot]:psCB_[slot];
        auto& cached=domain?sharedDSSources_[slot]:vertex?sharedVSSources_[slot]:sharedPSSources_[slot];
        const auto bytes=domain?dsSize_[slot]:vertex?vsSize_[slot]:psSize_[slot];
        const auto whole=domain?dsWhole_[slot]:vertex?vsWhole_[slot]:psWhole_[slot];
        if(!(mask&(1u<<slot))||(live&(1u<<slot))||!destination||!whole)return false;
        if(cached.Get()!=source){
            D3D11_BUFFER_DESC desc{};source->GetDesc(&desc);
            ComPtr<ID3D11Device> owner,canonical;source->GetDevice(owner.GetAddressOf());
            if(FAILED(device_->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))
                ||owner.Get()!=canonical.Get()||desc.BindFlags!=D3D11_BIND_CONSTANT_BUFFER
                ||desc.ByteWidth!=bytes||desc.MiscFlags)return false;
            cached=source;
        }
        context->CopyResource(destination.Get(),source);return true;
    }
    bool RefreshDomainMaterial(ID3D11DeviceContext1* context,UINT slot,ID3D11ShaderResourceView* source){
        if(!ready_||context!=captureContext_.Get()||slot>=16||!source||!(spec_.dsMaterialTextures&(1u<<slot)))return false;
        ComPtr<ID3D11ShaderResourceView> next;
        for(UINT i=0;i<16;++i)if(materialViews_[i]&&materialSources_[i].Get()==source){next=materialViews_[i];break;}
        if(!next&&dsSources_[slot].Get()==source)return true;
        if(!next&&FAILED(Material(device_.Get(),context,source,next)))return false;
        if(next.Get()!=dsViews_[slot].Get()){
            Scope scope(context,state_);if(!scope.Active())return false;auto* v=next.Get();context->DSSetShaderResources(slot,1,&v);
            dsViews_[slot]=next;
        }
        dsSources_[slot]=source;return true;
    }
    // Explicit measured normal-arm contract only. Live eye CBs never alias.
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    // Measured rigid equipment contract: native VS/PS share a whole64-byte
    // material CB5. Keep one private copy after validating the source bindings.
    bool ShareTemporalSurfaceConstant5(ID3D11DeviceContext1* context){
        constexpr UINT slot=5,bit=1u<<slot;
        if(!ready_||context!=captureContext_.Get()||spec_.instanceBytes!=112
            ||spec_.preserveTessellation||!(spec_.vsConstants&bit)||!(spec_.psConstants&bit)
            ||((spec_.liveVSConstants|spec_.livePSConstants)&bit)
            ||vsSize_[slot]!=64||psSize_[slot]!=64||!vsWhole_[slot]||!psWhole_[slot])return false;
        ComPtr<ID3D11Buffer> sources[2];UINT first[2]{},count[2]{};
        context->VSGetConstantBuffers1(slot,1,sources[0].GetAddressOf(),first,count);
        context->PSGetConstantBuffers1(slot,1,sources[1].GetAddressOf(),first+1,count+1);
        if(!sources[0]||sources[0]!=sources[1]||sources[0]!=sharedVSSources_[slot]
            ||sources[1]!=sharedPSSources_[slot]||first[0]||first[1]||count[0]<4||count[1]<4)return false;
        Scope scope(context,state_);if(!scope.Active())return false;
        auto* shared=vsCB_[slot].Get();context->PSSetConstantBuffers(slot,1,&shared);
        psCB_[slot]=vsCB_[slot];return true;
    }
#endif
    bool ShareSurfaceConstant5(ID3D11DeviceContext1* context){
        constexpr UINT slot=5,bit=1u<<slot;
        if(!ready_||context!=captureContext_.Get()||!spec_.preserveTessellation
          ||!(spec_.vsConstants&bit)||!(spec_.psConstants&bit)||!(spec_.dsConstants&bit)
          ||((spec_.liveVSConstants|spec_.livePSConstants|spec_.liveDSConstants)&bit)
          ||vsSize_[slot]!=64||psSize_[slot]!=64||dsSize_[slot]!=64
          ||!vsWhole_[slot]||!psWhole_[slot]||!dsWhole_[slot])return false;
        ComPtr<ID3D11Buffer> sources[3];UINT first[3]{},count[3]{};
        context->VSGetConstantBuffers1(slot,1,sources[0].GetAddressOf(),first,count);
        context->PSGetConstantBuffers1(slot,1,sources[1].GetAddressOf(),first+1,count+1);
        context->DSGetConstantBuffers1(slot,1,sources[2].GetAddressOf(),first+2,count+2);
        if(!sources[0]||sources[0]!=sources[1]||sources[0]!=sources[2])return false;
        for(unsigned i=0;i<3;++i)if(first[i]||count[i]<4)return false;
        Scope scope(context,state_);if(!scope.Active())return false;
        auto* shared=vsCB_[slot].Get();context->PSSetConstantBuffers(slot,1,&shared);context->DSSetConstantBuffers(slot,1,&shared);
        psCB_[slot]=vsCB_[slot];dsCB_[slot]=vsCB_[slot];return true;
    }
    bool ReadyFor(ID3D11DeviceContext1* context,unsigned phase,UINT outputs)const {
        return ready_&&context&&context==captureContext_.Get()&&spec_.phase==phase&&spec_.outputCount==outputs;
    }
    // Optional private PS variant, created once. Only the depth-aware charger
    // detail uses this; held/native replay leaves remapForegroundDepth false.
    HRESULT ConfigureForegroundDepth(const void* bytes,size_t size) {
        if(!ready_||!bytes||!size||(spec_.psConstants&(1u<<13)))return E_INVALIDARG;
        ComPtr<ID3D11PixelShader> shader,original;
        HRESULT hr=device_->CreatePixelShader(bytes,size,nullptr,shader.GetAddressOf());
        if(FAILED(hr))return hr;
        D3D11_BUFFER_DESC desc={};desc.ByteWidth=16;desc.Usage=D3D11_USAGE_DEFAULT;
        desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;ComPtr<ID3D11Buffer> buffer;
        hr=device_->CreateBuffer(&desc,nullptr,buffer.GetAddressOf());if(FAILED(hr))return hr;
        {Scope scope(captureContext_.Get(),state_);if(!scope.Active())return E_FAIL;
            captureContext_->PSGetShader(original.GetAddressOf(),nullptr,nullptr);}
        if(!original)return E_FAIL;
        foregroundPS_=shader;originalPS_=original;foregroundCB_=buffer;foregroundMappingValid_=false;return S_OK;
    }
    bool CanReplayStereo(ID3D11DeviceContext1* context,const EyeBindings (&eyes)[2])const {
        return context&&context==captureContext_.Get()&&ValidEye(eyes[0])&&ValidEye(eyes[1]);
    }
    bool ReplayStereo(ID3D11DeviceContext1* context,const EyeBindings (&eyes)[2],UINT first=0,UINT count=0) {
        if(first>spec_.indexCount)return false;
        if(!count)count=spec_.indexCount-first;
        if(!count||count>spec_.indexCount-first||first>UINT_MAX-spec_.startIndex)return false;
        // Validate BOTH eyes before any draw or input upload.
        if(!CanReplayStereo(context,eyes))return false;
        Scope scope(context,state_); if(!scope.Active())return false;
        const bool remapping=eyes[0].remapForegroundDepth||eyes[1].remapForegroundDepth;
        for(const EyeBindings& eye:eyes) {
            if(remapping){
                context->PSSetShader(eye.remapForegroundDepth?foregroundPS_.Get():originalPS_.Get(),nullptr,0);
                if(eye.remapForegroundDepth){
                    const float scale=1/(eye.viewport.MaxDepth-eye.viewport.MinDepth);
                    const float mapping[4]={scale,-eye.viewport.MinDepth*scale,0,0};
                    if(!foregroundMappingValid_||foregroundMapping_[0]!=mapping[0]||foregroundMapping_[1]!=mapping[1]){
                        context->UpdateSubresource(foregroundCB_.Get(),0,nullptr,mapping,0,0);
                        foregroundMapping_[0]=mapping[0];foregroundMapping_[1]=mapping[1];foregroundMappingValid_=true;
                    }
                    ID3D11Buffer*b=foregroundCB_.Get();context->PSSetConstantBuffers(13,1,&b);
                }
            }
            context->OMSetRenderTargets(eye.outputCount,eye.outputs,eye.depth);
            context->RSSetViewports(1,&eye.viewport); context->RSSetScissorRects(1,&eye.scissor);
            for(UINT i=0;i<14;++i) {
                if(eye.dsConstants[i].bytes)context->UpdateSubresource(dsCB_[i].Get(),0,nullptr,eye.dsConstants[i].bytes,0,0);
                if(eye.dsConstants[i].gpu||eyes[0].dsConstants[i].gpu){auto* b=eye.dsConstants[i].gpu?eye.dsConstants[i].gpu->Buffer():dsCB_[i].Get();context->DSSetConstantBuffers(i,1,&b);}
                if(eye.vsConstants[i].bytes) context->UpdateSubresource(vsCB_[i].Get(),0,nullptr,eye.vsConstants[i].bytes,0,0);
                if(eye.psConstants[i].bytes) context->UpdateSubresource(psCB_[i].Get(),0,nullptr,eye.psConstants[i].bytes,0,0);
                if(eye.vsConstants[i].gpu||eyes[0].vsConstants[i].gpu){
                    ID3D11Buffer*b=eye.vsConstants[i].gpu?eye.vsConstants[i].gpu->Buffer():vsCB_[i].Get();
                    context->VSSetConstantBuffers(i,1,&b);
                }
                if(eye.psConstants[i].gpu||eyes[0].psConstants[i].gpu){
                    ID3D11Buffer*b=eye.psConstants[i].gpu?eye.psConstants[i].gpu->Buffer():psCB_[i].Get();
                    context->PSSetConstantBuffers(i,1,&b);
                }
            }
            for(UINT i=0;i<16;++i) if(spec_.liveTextures & (1u<<i))
                context->PSSetShaderResources(i,1,&eye.liveTextures[i]);
            context->UpdateSubresource(instance_.Get(),0,nullptr,eye.instance,0,0);
            context->DrawIndexedInstanced(count,1,spec_.startIndex+first,spec_.baseVertex,spec_.startInstance);
        }
        // Never retain transient scene inputs or eye targets in an asset state.
        if(remapping){context->PSSetShader(originalPS_.Get(),nullptr,0);
            ID3D11Buffer*b=nullptr;context->PSSetConstantBuffers(13,1,&b);}
        for(UINT i=0;i<14;++i){
            if(eyes[0].dsConstants[i].gpu||eyes[1].dsConstants[i].gpu){auto* b=dsCB_[i].Get();context->DSSetConstantBuffers(i,1,&b);}
            if(eyes[0].vsConstants[i].gpu||eyes[1].vsConstants[i].gpu){ID3D11Buffer*b=vsCB_[i].Get();context->VSSetConstantBuffers(i,1,&b);}
            if(eyes[0].psConstants[i].gpu||eyes[1].psConstants[i].gpu){ID3D11Buffer*b=psCB_[i].Get();context->PSSetConstantBuffers(i,1,&b);}
        }
        context->OMSetRenderTargets(0,nullptr,nullptr);
        ID3D11ShaderResourceView* nullView=nullptr;
        for(UINT i=0;i<16;++i) if(spec_.liveTextures & (1u<<i)) context->PSSetShaderResources(i,1,&nullView);
        return true;
    }
};
}

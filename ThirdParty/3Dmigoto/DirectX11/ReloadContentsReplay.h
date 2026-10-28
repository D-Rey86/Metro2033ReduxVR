#pragma once
#include "NativeVisualAcquisition.h"
#include "ReloadMagazineAppearance.h"
#include <memory>

// The exact qualified native draws and materials use the existing opaque
// equipment pass, eye constants, environment input, stereo outputs and depth.
// Acquisition happens once per native asset/lifetime; no GPU readback occurs.
namespace ReloadContentsReplay {
using namespace NativeVisualReplay;
struct Asset {
    std::uintptr_t identity=0;std::uint64_t lifetime=0;
    Pass parts[3];unsigned attempted=0,ready=0;bool tessellated[3]={};
};
static std::vector<std::unique_ptr<Asset>> assets;
static Asset* last=nullptr;
static ComPtr<ID3D11Buffer> springIndices;
static ID3D11Device1* preparedDevice=nullptr;
static constexpr UINT SpringIndexCount=2418;
static HRESULT LoadFreshPoses(const wchar_t* path){
    FILE* file=nullptr;if(!path||_wfopen_s(&file,path,L"rb")||!file)return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::FreshPoses> data(new(std::nothrow) ReloadMagazineAppearance::FreshPoses);
    if(!data){fclose(file);return E_OUTOFMEMORY;}
    const bool complete=fread(header.data(),sizeof(header),1,file)==1
        &&fread(data.get(),sizeof(*data),1,file)==1&&fgetc(file)==EOF;fclose(file);
    if(!complete||memcmp(header.data(),"MRFRESH1",8)
        ||memcmp(header.data()+16,"dbaefd7e6389920d8d4ef7e9f45cf6e8c781971ede26f8e58f2558de53a4bed8",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    std::uint64_t fingerprint=14695981039346656037ull,expected=0;memcpy(&expected,header.data()+8,8);
    const auto* bytes=reinterpret_cast<const unsigned char*>(data.get());
    for(unsigned i=0;i<sizeof(*data);++i){fingerprint^=bytes[i];fingerprint*=1099511628211ull;}
    if(fingerprint!=expected)return E_INVALIDARG;
    for(const auto& pose:data->bones)for(const auto& bone:pose)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    return VRPose::SetReloadFreshPoses(data.get())?S_OK:E_OUTOFMEMORY;
}
static HRESULT Initialize(ID3D11Device1* device,const wchar_t* path,const wchar_t* freshPath){
    if(preparedDevice==device&&springIndices)return S_OK;
    if(!device||!path)return E_INVALIDARG;
    FILE* file=nullptr;if(_wfopen_s(&file,path,L"rb")||!file)return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,SpringIndexCount> data{};
    const bool complete=fread(data.data(),sizeof(data),1,file)==1&&fgetc(file)==EOF;fclose(file);
    if(!complete)return E_INVALIDARG;
    for(auto index:data)if(index>=7179)return E_INVALIDARG;
    std::uint64_t fingerprint=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(data.data());
    for(unsigned i=0;i<sizeof(data);++i){fingerprint^=bytes[i];fingerprint*=1099511628211ull;}
    if(fingerprint!=0x6481503331535636ull)return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(data);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=data.data();ComPtr<ID3D11Buffer> candidate;
    auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());
    if(SUCCEEDED(result))result=LoadFreshPoses(freshPath);
    if(SUCCEEDED(result)){springIndices=candidate;preparedDevice=device;}return result;
}
static Asset* Find(std::uint64_t lifetime,std::uintptr_t identity){
    if(last&&last->lifetime==lifetime&&last->identity==identity)return last;
    for(auto& asset:assets)if(asset->lifetime==lifetime&&asset->identity==identity)return last=asset.get();
    return nullptr;
}
static HRESULT GeometryRange(ID3D11Device1* device,ID3D11DeviceContext1* context,unsigned slot,
    UINT start,INT base,ComPtr<ID3D11Buffer>& vertices,ComPtr<ID3D11Buffer>& indices){
    // GPU/archive byte equality established all three complete ranges. These
    // are model counts, not a guess at the global vertex pool's allocation.
    static const UINT vertexCounts[3]={7179,1845,360},indexCounts[3]={19221,7560,810};
    if(slot>=3||base<0)return E_INVALIDARG;
    ComPtr<ID3D11Buffer> vb,ib;UINT stride=0,vbOffset=0,ibOffset=0;DXGI_FORMAT format{};
    context->IAGetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&vbOffset);context->IAGetIndexBuffer(ib.GetAddressOf(),&format,&ibOffset);
    if(!vb||!ib||stride!=32||format!=DXGI_FORMAT_R16_UINT)return E_INVALIDARG;
    D3D11_BUFFER_DESC vbDesc{},ibDesc{};vb->GetDesc(&vbDesc);ib->GetDesc(&ibDesc);
    const auto vertexBegin=static_cast<unsigned long long>(vbOffset)+static_cast<unsigned long long>(base)*32;
    const auto indexBegin=static_cast<unsigned long long>(ibOffset)+static_cast<unsigned long long>(start)*2;
    const UINT vertexBytes=vertexCounts[slot]*32,indexBytes=indexCounts[slot]*2;
    if(vertexBegin>vbDesc.ByteWidth||vertexBytes>vbDesc.ByteWidth-vertexBegin
        ||indexBegin>ibDesc.ByteWidth||indexBytes>ibDesc.ByteWidth-indexBegin)return E_INVALIDARG;
    auto copy=[&](ID3D11Buffer* source,UINT begin,UINT bytes,UINT binding,ComPtr<ID3D11Buffer>& out){
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=binding;
        auto result=device->CreateBuffer(&desc,nullptr,out.GetAddressOf());if(FAILED(result))return result;
        const D3D11_BOX box{begin,0,0,begin+bytes,1,1};context->CopySubresourceRegion(out.Get(),0,0,0,0,source,0,&box);return S_OK;
    };
    auto result=copy(vb.Get(),UINT(vertexBegin),vertexBytes,D3D11_BIND_VERTEX_BUFFER,vertices);
    if(FAILED(result))return result;
    if(!slot){if(!springIndices||preparedDevice!=device)return E_PENDING;indices=springIndices;return S_OK;}
    return copy(ib.Get(),UINT(indexBegin),indexBytes,D3D11_BIND_INDEX_BUFFER,indices);
}
static void Capture(ID3D11DeviceContext1* context,unsigned indices,unsigned eye,
    UINT startIndex,INT baseVertex,UINT startInstance){
    const auto slot=ReloadMagazineAppearance::Slot(indices);std::uint64_t lifetime=0;std::uintptr_t identity=0;
    // Native weapon draws can precede cold body-asset initialization. Wait for
    // that existing initialization rather than permanently consuming a part's
    // single acquisition attempt before its immutable indices are available.
    if(eye||slot>=3||startInstance||!springIndices
        ||!VRPose::GetReloadContentsIdentity(slot,&lifetime,&identity))return;
    auto* asset=Find(lifetime,identity);
    if(!asset){
        if(last&&last->lifetime!=lifetime){assets.clear();last=nullptr;}
        std::unique_ptr<Asset> next(new(std::nothrow) Asset);if(!next)return;
        next->identity=identity;next->lifetime=lifetime;asset=next.get();
        try{assets.push_back(std::move(next));}catch(const std::bad_alloc&){return;}last=asset;
    }
    if(asset->attempted&(1u<<slot)){VRPose::SetReloadContentsVisualReady(lifetime,identity,asset->ready);return;}
    asset->attempted|=1u<<slot;
    ComPtr<ID3D11Device> base;ComPtr<ID3D11Device1> device;context->GetDevice(base.GetAddressOf());
    auto result=base.As(&device);
    if(SUCCEEDED(result)){
        auto spec=AcquisitionProbe::Spec(0);spec.indexCount=slot?indices:SpringIndexCount;
        D3D11_PRIMITIVE_TOPOLOGY topology{};context->IAGetPrimitiveTopology(&topology);
        if(topology==D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST&&slot<2){
            ComPtr<ID3D11HullShader> hull;ComPtr<ID3D11DomainShader> domain;
            context->HSGetShader(hull.GetAddressOf(),nullptr,nullptr);context->DSGetShader(domain.GetAddressOf(),nullptr,nullptr);
            const auto hs=FastLookupShaderHash(hull.Get()),ds=FastLookupShaderHash(domain.Get());
            static constexpr std::uint64_t hullHash[2]={0x4389A2E733604E09ull,0x8BF3CC0AC76E07C4ull};
            static constexpr std::uint64_t domainHash[2]={0x879C5F2D616D1716ull,0x5F26ACBF2EE1482Cull};
            if(hs==G->mShaders.end()||ds==G->mShaders.end()||hs->second!=hullHash[slot]||ds->second!=domainHash[slot])return;
            // Both measured hull shaders have no resource inputs. Root domain
            // 879C reads only eye CB1; cartridge domain 5F26 also reads frozen
            // surface CB5 and the native bump/sampler at t0/s1.
            spec.preserveTessellation=true;spec.dsConstants=spec.liveDSConstants=1u<<1;
            if(slot==1){spec.dsConstants|=1u<<5;spec.dsMaterialTextures=1;spec.dsSamplers=1u<<1;}
            asset->tessellated[slot]=true;
        }
        ComPtr<ID3D11Buffer> vertices,indexBuffer;
        result=GeometryRange(device.Get(),context,slot,startIndex,baseVertex,vertices,indexBuffer);
        if(SUCCEEDED(result)){
            CaptureOverrides compact;compact.vertices=vertices.Get();compact.indices=indexBuffer.Get();
            compact.stride=32;compact.indexFormat=DXGI_FORMAT_R16_UINT;
            result=asset->parts[slot].Capture(device.Get(),context,spec,&compact);
        }
    }
    if(SUCCEEDED(result))asset->ready|=1u<<slot;
    VRPose::SetReloadContentsVisualReady(lifetime,identity,asset->ready);
}
static bool Replay(ID3D11DeviceContext1* context,const ReloadMagazineAppearance::Snapshot& appearance,
    const EyeBindings (&eyes)[2]){
    const auto* asset=Find(appearance.lifetime,appearance.asset);
    if(!asset||asset->ready!=7||appearance.mask!=7)return false;
    auto* mutableAsset=last;
    for(unsigned slot=0;slot<3;++slot){
        float instance[16];memcpy(instance,eyes[0].instance,12*sizeof(float));
        memcpy(instance+12,appearance.material[slot],4*sizeof(float));
        EyeBindings partEyes[2]={eyes[0],eyes[1]};for(auto& eye:partEyes){eye.instance=instance;
            if(asset->tessellated[slot])eye.dsConstants[1]=eye.vsConstants[1];}
        auto& pass=mutableAsset->parts[slot];
        if(!pass.UploadSharedVSConstant(context,8,appearance.palette[slot],sizeof(appearance.palette[slot]))
            ||!pass.ReplayStereo(context,partEyes))return false;
    }
    return true;
}
}

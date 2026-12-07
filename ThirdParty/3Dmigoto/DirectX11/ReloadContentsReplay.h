#pragma once
#include "ReloadPouchReserve.h"
#include "NativeVisualAcquisition.h"
#include "ReloadMagazineAppearance.h"
#include "ManualReloadAbzats.h"
#include "ManualReloadAKSU.h"
#include "ManualReloadAssets.h"
#include <memory>

// The exact qualified native draws and materials use the existing opaque
// equipment pass, eye constants, environment input, stereo outputs and depth.
// Acquisition happens once per native asset/lifetime; no GPU readback occurs.
namespace ReloadContentsReplay {
using namespace NativeVisualReplay;
struct Asset {
    std::uintptr_t identity=0;std::uint64_t lifetime=0;
    Pass parts[3];unsigned attempted=0,ready=0;bool tessellated[3]={};
    bool strip=false,shell=false,bullet=false,bullpup=false,beltBox=false,vsv=false,shambler=false,tikhar=false,helsing=false,hellbreath=false,bigun=false,flame=false,aksu=false;
    ID3D11ShaderResourceView* flameMaterial[3]={};
};
static std::vector<std::unique_ptr<Asset>> assets;
static Asset* last=nullptr;
static ComPtr<ID3D11ShaderResourceView> brassColor;
static void PrepareBrassColor(ID3D11Device1* device){
    static ID3D11Device1* prepared=nullptr;
    if(device==prepared)return;
    prepared=device;brassColor.Reset();
    // Only the separate cartridge and tip draws use this base color.
    // Keep their native lighting, roughness, normals and depth.
    const unsigned char rgba[]={188,137,65,255};
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=desc.Height=desc.MipLevels=desc.ArraySize=1;
    desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA data={rgba,sizeof(rgba),0};
    ComPtr<ID3D11Texture2D> texture;
    if(SUCCEEDED(device->CreateTexture2D(&desc,&data,texture.GetAddressOf())))
        device->CreateShaderResourceView(texture.Get(),nullptr,brassColor.GetAddressOf());
}
static ComPtr<ID3D11Buffer> springIndices,aksuSpringIndices;
static ID3D11Device1* preparedAKSUDevice=nullptr;
static ComPtr<ID3D11Buffer> stripIndices,bullpupIndices,beltBoxIndices,vsvIndices,tikharIndices,helsingIndices,helsingReceiverIndices,hellbreathIndices,flameIndices,flameReceiverIndices;
static ID3D11Device1* preparedDevice=nullptr;
static ID3D11Device1* preparedStripDevice=nullptr;
static ID3D11Device1* preparedBullpupDevice=nullptr;
static constexpr UINT BullpupIndexCount=3126;
static constexpr UINT VSVIndexCount=2934,TikharIndexCount=3315;
static ID3D11Device1* preparedTikharDevice=nullptr;
static ID3D11Device1* preparedHelsingDevice=nullptr;
static constexpr UINT HelsingIndexCount=2466,HellbreathIndexCount=4521;
static ID3D11Device1* preparedHellbreathDevice=nullptr;
static ID3D11Device1* preparedFlameDevice=nullptr;
static constexpr UINT FlameIndexCount=2016;
static ID3D11Device1* preparedVSVDevice=nullptr;
static constexpr UINT BeltBoxIndexCount=4464;
static ID3D11Device1* preparedBeltBoxDevice=nullptr;
static constexpr UINT SpringIndexCount=2418;
static constexpr UINT StripIndexCount=1068;
static ComPtr<ID3D11Buffer> shamblerIndices[2];
static ID3D11Device1* preparedShamblerDevice=nullptr;

enum class LooseRound { Duplet, Shambler, Bigun, Revolver };
struct LooseGeometry {
    ComPtr<ID3D11Buffer> vertices, indices;
    UINT count = 0;
    bool attempted = false;
};

static const LooseGeometry& LooseRoundGeometry(ID3D11Device1* device, LooseRound round)
{
    static ID3D11Device1* owner = nullptr;
    static std::array<LooseGeometry,4> meshes;
    if (owner != device) { meshes = {}; owner = device; }
    const auto type = unsigned(round);
    auto& mesh = meshes[type];
    if (mesh.attempted) return mesh;
    mesh.attempted = true;
    static const wchar_t* names[] = {L"duplet", L"shambler", L"bigun", L"revolver"};
    wchar_t relative[64], path[MAX_PATH];
    if (swprintf_s(relative,L"manual-reload\\loose\\%s.bin",names[type]) < 0
        || !BuildVisualChargerPath(relative,path)) return mesh;
    ManualReloadAssets::Reader file;
    struct Header { char magic[4]; UINT vertices, indices; } header{};
    std::array<unsigned char, 640*32> data;
    std::array<unsigned short, 1680> indices;
    if (!file.Open(path) || !file.Read(&header,sizeof(header)) || memcmp(header.magic,"MRG1",4)
        || !header.vertices || header.vertices > data.size()/32 || !header.indices
        || header.indices > indices.size() || header.indices%3) return mesh;
    const UINT vertexBytes = header.vertices*32;
    const UINT indexBytes = header.indices*sizeof(indices[0]);
    if (!file.Read(data.data(),vertexBytes) || !file.Read(indices.data(),indexBytes) || !file.End()) return mesh;
    for (UINT i = 0; i < header.indices; ++i) if (indices[i] >= header.vertices) return mesh;
    const D3D11_BUFFER_DESC vertexDesc{vertexBytes,D3D11_USAGE_IMMUTABLE,D3D11_BIND_VERTEX_BUFFER,0,0,0};
    const D3D11_BUFFER_DESC indexDesc{indexBytes,D3D11_USAGE_IMMUTABLE,D3D11_BIND_INDEX_BUFFER,0,0,0};
    const D3D11_SUBRESOURCE_DATA vertexData{data.data(),0,0}, indexData{indices.data(),0,0};
    ComPtr<ID3D11Buffer> vb, ib;
    if (SUCCEEDED(device->CreateBuffer(&vertexDesc,&vertexData,vb.GetAddressOf()))
        && SUCCEEDED(device->CreateBuffer(&indexDesc,&indexData,ib.GetAddressOf()))) {
        mesh.vertices = std::move(vb);
        mesh.indices = std::move(ib);
        mesh.count = header.indices;
    }
    return mesh;
}

static HRESULT InitializeShambler(ID3D11Device1* device,const wchar_t* shellPath,const wchar_t* tipPath){
    if(preparedShamblerDevice==device&&shamblerIndices[0]&&shamblerIndices[1])return S_OK;
    if(!device||!shellPath||!tipPath)return E_INVALIDARG;
    const wchar_t* paths[]={shellPath,tipPath};const UINT counts[]={522,6},vertices[]={1136,32};
    const std::uint64_t hashes[]={0x50788f60e7d0426full,0xd742e5d00f55ea2cull};ComPtr<ID3D11Buffer> candidate[2];
    for(unsigned part=0;part<2;++part){
        ManualReloadAssets::Reader file;if(!file.Open(paths[part]))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        unsigned short data[522]={};const UINT bytes=counts[part]*2;
        const bool complete=file.Read(data,bytes)&&file.End();file.Close();if(!complete)return E_INVALIDARG;
        std::uint64_t hash=14695981039346656037ull;const auto* raw=reinterpret_cast<const unsigned char*>(data);
        for(unsigned i=0;i<bytes;++i){hash^=raw[i];hash*=1099511628211ull;}if(hash!=hashes[part])return E_INVALIDARG;
        for(unsigned i=0;i<counts[part];++i)if(data[i]>=vertices[part])return E_INVALIDARG;
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
        D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=data;const auto hr=device->CreateBuffer(&desc,&initial,candidate[part].GetAddressOf());if(FAILED(hr))return hr;
    }
    shamblerIndices[0]=candidate[0];shamblerIndices[1]=candidate[1];preparedShamblerDevice=device;return S_OK;
}
static HRESULT InitializeStrip(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath){
    if(preparedStripDevice==device&&stripIndices)return S_OK;
    if(!device||!indicesPath||!posesPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,StripIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0xaa641d9c57704d3dull)return E_INVALIDARG;
    for(auto value:indices)if(value>=5699)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::StripPoses> poses(new(std::nothrow) ReloadMagazineAppearance::StripPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRSTRIP1",8)
        ||memcmp(header.data()+16,"f10c0388130db2a3de5b218ba0584c56e1da136da60e509652dad50becaa0ef9",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!VRPose::SetReloadStripPoses(poses.get()))return E_OUTOFMEMORY;
    stripIndices=candidate;preparedStripDevice=device;return S_OK;
}
static HRESULT InitializeBullpup(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath){
    if(preparedBullpupDevice==device&&bullpupIndices)return S_OK;
    if(!device||!indicesPath||!posesPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,BullpupIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0x16aacec9ffdb3cc4ull)return E_INVALIDARG;
    for(auto value:indices)if(value>=4696)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::BullpupPoses> poses(new(std::nothrow) ReloadMagazineAppearance::BullpupPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRBULLP1",8)
        ||memcmp(header.data()+16,"d3a5f2e2cf73687c41a4d026fad74ad113f3956303698f4831b5aba3b9a716eb",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!VRPose::SetReloadBullpupPoses(poses.get()))return E_OUTOFMEMORY;
    bullpupIndices=candidate;preparedBullpupDevice=device;return S_OK;
}
static HRESULT InitializeHelsing(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath,const wchar_t* receiverPath){
    if(preparedHelsingDevice==device&&helsingIndices&&helsingReceiverIndices)return S_OK;
    if(!device||!indicesPath||!posesPath||!receiverPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,HelsingIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0xfe7d9beeade2e1eeull)return E_INVALIDARG;
    for(auto value:indices)if(value>=3935)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::HelsingPoses> poses(new(std::nothrow) ReloadMagazineAppearance::HelsingPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRHELS01",8)
        ||memcmp(header.data()+16,"2dbaaa2cca84f32082f5a83fa7f1c3b53eef2e7580c5666322ede1afdaa21cbb",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected||hash!=0xef6dd5e08b6c1829ull)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!file.Open(receiverPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,10926> receiver{};complete=file.Read(receiver.data(),sizeof(receiver))&&file.End();file.Close();if(!complete)return E_INVALIDARG;
    hash=14695981039346656037ull;bytes=reinterpret_cast<const unsigned char*>(receiver.data());for(unsigned i=0;i<sizeof(receiver);++i){hash^=bytes[i];hash*=1099511628211ull;}if(hash!=0xfeaa219f4013f5bcull)return E_INVALIDARG;
    for(auto value:receiver)if(value>=3935)return E_INVALIDARG;
    desc.ByteWidth=sizeof(receiver);initial.pSysMem=receiver.data();ComPtr<ID3D11Buffer> receiverCandidate;
    const auto receiverResult=device->CreateBuffer(&desc,&initial,receiverCandidate.GetAddressOf());if(FAILED(receiverResult))return receiverResult;
    if(!VRPose::SetReloadHelsingPoses(poses.get()))return E_OUTOFMEMORY;
    helsingReceiverIndices=receiverCandidate;
    helsingIndices=candidate;preparedHelsingDevice=device;return S_OK;
}
static HRESULT InitializeFlame(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath,const wchar_t* receiverPath){
    if(preparedFlameDevice==device&&flameIndices&&flameReceiverIndices)return S_OK;
    if(!device||!indicesPath||!posesPath||!receiverPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,FlameIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0xe03511d156c77b7cull)return E_INVALIDARG;
    for(auto value:indices)if(value>=13480)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::FlamePose> poses(new(std::nothrow) ReloadMagazineAppearance::FlamePose);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRFLAM01",8)
        ||memcmp(header.data()+16,"c01aff9bf2368ef80cdb064e19839171d6ca4ec8fc978302f6d97bcc7105e25e",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected||hash!=0x4b39976c78b06c08ull)return E_INVALIDARG;
    for(const auto& bone:poses->bones)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!file.Open(receiverPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,40740> receiver{};complete=file.Read(receiver.data(),sizeof(receiver))&&file.End();file.Close();if(!complete)return E_INVALIDARG;
    hash=14695981039346656037ull;bytes=reinterpret_cast<const unsigned char*>(receiver.data());for(unsigned i=0;i<sizeof(receiver);++i){hash^=bytes[i];hash*=1099511628211ull;}if(hash!=0x6e662848e3198500ull)return E_INVALIDARG;
    for(auto value:receiver)if(value>=13480)return E_INVALIDARG;
    desc.ByteWidth=sizeof(receiver);initial.pSysMem=receiver.data();ComPtr<ID3D11Buffer> receiverCandidate;
    const auto receiverResult=device->CreateBuffer(&desc,&initial,receiverCandidate.GetAddressOf());if(FAILED(receiverResult))return receiverResult;
    if(!VRPose::SetReloadFlamePose(poses.get()))return E_OUTOFMEMORY;
    flameReceiverIndices=receiverCandidate;
    flameIndices=candidate;preparedFlameDevice=device;return S_OK;
}
static HRESULT InitializeHellbreath(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath){
    if(preparedHellbreathDevice==device&&hellbreathIndices)return S_OK;
    if(!device||!indicesPath||!posesPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,HellbreathIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0x9f89040a09166ae8ull)return E_INVALIDARG;
    for(auto value:indices)if(value>=1173)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::HellbreathPoses> poses(new(std::nothrow) ReloadMagazineAppearance::HellbreathPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRHELL01",8)
        ||memcmp(header.data()+16,"7d470ee43360bb28d0b035ae0ef6a2cc16b5c4314058da394cbcd2e54bc86f10",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected||hash!=0x1190b8dd1b878fabull)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!VRPose::SetReloadHellbreathPoses(poses.get()))return E_OUTOFMEMORY;
    hellbreathIndices=candidate;preparedHellbreathDevice=device;return S_OK;
}
static HRESULT InitializeTikhar(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath){
    if(preparedTikharDevice==device&&tikharIndices)return S_OK;
    if(!device||!indicesPath||!posesPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,TikharIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0x39721cf1b2078d71ull)return E_INVALIDARG;
    for(auto value:indices)if(value>=6918)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::TikharPoses> poses(new(std::nothrow) ReloadMagazineAppearance::TikharPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRTIKH01",8)
        ||memcmp(header.data()+16,"e900916808859d40ae53e26ee2ed6f5fdeece5c00c26f7ceba11a1c139bbe187",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected||hash!=0x0d477217f9499d54ull)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!VRPose::SetReloadTikharPoses(poses.get()))return E_OUTOFMEMORY;
    tikharIndices=candidate;preparedTikharDevice=device;return S_OK;
}
static HRESULT InitializeVSV(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath){
    if(preparedVSVDevice==device&&vsvIndices)return S_OK;
    if(!device||!indicesPath||!posesPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,VSVIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0xc1d5fc69c400b853ull)return E_INVALIDARG;
    for(auto value:indices)if(value>=4688)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::VSVPoses> poses(new(std::nothrow) ReloadMagazineAppearance::VSVPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRVSV001",8)
        ||memcmp(header.data()+16,"8ea82f1e77f5a2087bcf59e3a0a585b0bc043a7abdeb85c6837bffb962015d38",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!VRPose::SetReloadVSVPoses(poses.get()))return E_OUTOFMEMORY;
    vsvIndices=candidate;preparedVSVDevice=device;return S_OK;
}
static HRESULT InitializeBeltBox(ID3D11Device1* device,const wchar_t* indicesPath,const wchar_t* posesPath){
    if(preparedBeltBoxDevice==device&&beltBoxIndices)return S_OK;
    if(!device||!indicesPath||!posesPath)return E_INVALIDARG;
    ManualReloadAssets::Reader file;if(!file.Open(indicesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,BeltBoxIndexCount> indices{};
    bool complete=file.Read(indices.data(),sizeof(indices))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull;
    const auto* bytes=reinterpret_cast<const unsigned char*>(indices.data());
    for(unsigned i=0;i<sizeof(indices);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=0x85cd0bed3af22352ull)return E_INVALIDARG;
    for(auto value:indices)if(value>=4961)return E_INVALIDARG;
    if(!file.Open(posesPath))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::BeltBoxPoses> poses(new(std::nothrow) ReloadMagazineAppearance::BeltBoxPoses);
    if(!poses){file.Close();return E_OUTOFMEMORY;}
    complete=file.Read(header.data(),sizeof(header))&&file.Read(poses.get(),sizeof(*poses))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRABZAT1",8)
        ||memcmp(header.data()+16,"96eb6ca5a557625ac6a8329bc6dd11fc58a1cc3da7d64e042e28341dd8d48c26",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    hash=14695981039346656037ull;std::uint64_t expected=0;memcpy(&expected,header.data()+8,8);
    bytes=reinterpret_cast<const unsigned char*>(poses.get());
    for(unsigned i=0;i<sizeof(*poses);++i){hash^=bytes[i];hash*=1099511628211ull;}
    if(hash!=expected)return E_INVALIDARG;
    for(const auto& count:poses->bones)for(const auto& bone:count)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(indices);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=indices.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());if(FAILED(result))return result;
    if(!VRPose::SetReloadBeltBoxPoses(poses.get()))return E_OUTOFMEMORY;
    beltBoxIndices=candidate;preparedBeltBoxDevice=device;return S_OK;
}
static HRESULT LoadExtendedPoses(const wchar_t* path){
    ManualReloadAssets::Reader file;if(!path||!file.Open(path))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};std::unique_ptr<ReloadMagazineAppearance::ExtendedPoses> data(new(std::nothrow) ReloadMagazineAppearance::ExtendedPoses);
    if(!data){file.Close();return E_OUTOFMEMORY;}const bool complete=file.Read(header.data(),sizeof(header))&&file.Read(data.get(),sizeof(*data))&&file.End();file.Close();
    if(!complete||memcmp(header.data(),"MRKAL451",8)||memcmp(header.data()+16,"e23abed1a9bbc2b7a4fd8b5dbb45982a26189fbcfa3273afd8cda4fe253bceaa",64)
        ||memcmp(header.data()+80,"183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15",64))return E_INVALIDARG;
    std::uint64_t hash=14695981039346656037ull,expected=0;memcpy(&expected,header.data()+8,8);const auto* bytes=reinterpret_cast<const unsigned char*>(data.get());
    for(unsigned i=0;i<sizeof(*data);++i){hash^=bytes[i];hash*=1099511628211ull;}if(hash!=expected||hash!=0x703a8a374e3bd673ull)return E_INVALIDARG;
    for(const auto& pose:data->bones)for(const auto& bone:pose)for(float value:bone)if(!std::isfinite(value))return E_INVALIDARG;
    return VRPose::SetReloadExtendedPoses(data.get())?S_OK:E_OUTOFMEMORY;
}
static HRESULT LoadFreshPoses(const wchar_t* path){
    ManualReloadAssets::Reader file;if(!path||!file.Open(path))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned char,144> header{};
    std::unique_ptr<ReloadMagazineAppearance::FreshPoses> data(new(std::nothrow) ReloadMagazineAppearance::FreshPoses);
    if(!data){file.Close();return E_OUTOFMEMORY;}
    const bool complete=file.Read(header.data(),sizeof(header))
        &&file.Read(data.get(),sizeof(*data))&&file.End();file.Close();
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
    ManualReloadAssets::Reader file;if(!file.Open(path))return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    std::array<unsigned short,SpringIndexCount> data{};
    const bool complete=file.Read(data.data(),sizeof(data))&&file.End();file.Close();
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
// AKSU shares the exact AK skeleton, follower control and rigid magazine.
// Its spring triangles use different vertex indices in its shorter body mesh.
static HRESULT InitializeAKSU(ID3D11Device1* device,const wchar_t* path){
    if(preparedAKSUDevice==device&&aksuSpringIndices)return S_OK;
    ManualReloadAssets::Reader file;if(!device||!path||!file.Open(path))return E_INVALIDARG;
    std::array<unsigned short,ManualReloadAKSU::SpringIndices> data{};
    const bool complete=file.Read(data.data(),sizeof(data))&&file.End();file.Close();
    if(!complete)return E_INVALIDARG;
    std::uint64_t fingerprint=14695981039346656037ull;const auto* bytes=reinterpret_cast<const unsigned char*>(data.data());
    for(unsigned i=0;i<sizeof(data);++i){fingerprint^=bytes[i];fingerprint*=1099511628211ull;}
    if(fingerprint!=ManualReloadAKSU::SpringFingerprint)return E_INVALIDARG;
    for(auto index:data)if(index>=ManualReloadAKSU::BodyVertices)return E_INVALIDARG;
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(data);desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initial{};initial.pSysMem=data.data();ComPtr<ID3D11Buffer> candidate;
    const auto result=device->CreateBuffer(&desc,&initial,candidate.GetAddressOf());
    if(SUCCEEDED(result)){aksuSpringIndices=candidate;preparedAKSUDevice=device;}return result;
}
static Asset* Find(std::uint64_t lifetime,std::uintptr_t identity){
    if(last&&last->lifetime==lifetime&&last->identity==identity)return last;
    for(auto& asset:assets)if(asset->lifetime==lifetime&&asset->identity==identity)return last=asset.get();
    return nullptr;
}
// Root and detailed surfaces have different domain inputs. The native
// triangle-list variant uses the same replay spec without tessellation.
enum Surface : unsigned { RootSurface=1, DetailedSurface=2 };
static bool ConfigureSurface(ID3D11DeviceContext1* context,PassSpec& spec,unsigned allowed){
    D3D11_PRIMITIVE_TOPOLOGY topology{};
    context->IAGetPrimitiveTopology(&topology);
    if(topology!=D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST)return true;

    ComPtr<ID3D11HullShader> hull;
    ComPtr<ID3D11DomainShader> domain;
    context->HSGetShader(hull.GetAddressOf(),nullptr,nullptr);
    context->DSGetShader(domain.GetAddressOf(),nullptr,nullptr);
    const auto hs=FastLookupShaderHash(hull.Get()),ds=FastLookupShaderHash(domain.Get());
    if(hs==G->mShaders.end()||ds==G->mShaders.end())return false;
    const bool detailed=hs->second==0x8BF3CC0AC76E07C4ull&&ds->second==0x5F26ACBF2EE1482Cull;
    const bool root=hs->second==0x4389A2E733604E09ull&&ds->second==0x879C5F2D616D1716ull;
    if(!(detailed&&(allowed&DetailedSurface))&&!(root&&(allowed&RootSurface)))return false;

    spec.preserveTessellation=true;
    spec.dsConstants=spec.liveDSConstants=1u<<1;
    if(detailed){
        spec.dsConstants|=1u<<5;
        spec.dsMaterialTextures=1;
        spec.dsSamplers=1u<<1;
    }
    return true;
}
static void CaptureShell(ID3D11DeviceContext1* context,const ViewmodelRasterParity& parity,
    unsigned eye,UINT start,INT base,UINT startInstance,unsigned part){
    std::uint64_t lifetime=0;std::uintptr_t identity=0;bool bullet=false,shambler=false;
    if(eye||startInstance||base<0||!VRPose::GetLooseReloadIdentity(&lifetime,&identity,&bullet,&shambler,part))return;
    auto* asset=Find(lifetime,identity);
    if(!asset){
        if(last&&last->lifetime!=lifetime){assets.clear();last=nullptr;}
        std::unique_ptr<Asset> next(new(std::nothrow) Asset);if(!next)return;
        next->identity=identity;next->lifetime=lifetime;next->shell=true;next->bullet=bullet;next->shambler=shambler;asset=next.get();
        try{assets.push_back(std::move(next));}catch(const std::bad_alloc&){return;}last=asset;
    }
    if(!asset->shell||asset->bullet!=bullet||asset->shambler!=shambler||(!shambler&&part))return;
    const unsigned complete=shambler?3u:1u;
    if(asset->attempted&(1u<<part)){VRPose::SetLooseReloadVisualReady(lifetime,identity,asset->ready==complete);return;}
    ViewmodelRasterParity::NativeCapture native(context,parity);
    ComPtr<ID3D11Device> owner;ComPtr<ID3D11Device1> device;context->GetDevice(owner.GetAddressOf());
    if(FAILED(owner.As(&device)))return;
    ComPtr<ID3D11Buffer> vertices,indices;UINT stride=0,vertexOffset=0,indexOffset=0;DXGI_FORMAT format{};
    context->IAGetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&vertexOffset);
    context->IAGetIndexBuffer(indices.GetAddressOf(),&format,&indexOffset);
    if(!vertices||!indices||stride!=32||format!=DXGI_FORMAT_R16_UINT)return;
    D3D11_BUFFER_DESC vd{},id{};vertices->GetDesc(&vd);indices->GetDesc(&id);
    const auto vertexBegin=static_cast<unsigned long long>(vertexOffset)+static_cast<unsigned long long>(base)*32;
    const auto indexBegin=static_cast<unsigned long long>(indexOffset)+static_cast<unsigned long long>(start)*2;
    const UINT vertexBytes=(shambler?(part?32u:1136u):bullet?1940u:416u)*32,indexCount=shambler?(part?6u:522u):bullet?6840u:1056u;
    if(vertexBegin>vd.ByteWidth||vertexBytes>vd.ByteWidth-vertexBegin||indexBegin>id.ByteWidth||(shambler?(part?48u:4176u):indexCount)*2>id.ByteWidth-indexBegin)return;
    auto spec=AcquisitionProbe::Spec(0);
    spec.indexCount=indexCount;
    spec.instanceCapacity=ReloadPouchReserve::MaxCarrierSlots;
    // Both Shambler shell parts use the measured detailed domain shader.
    if(shambler&&!ConfigureSurface(context,spec,DetailedSurface))return;
    ComPtr<ID3D11Buffer> copiedVertices,copiedIndices;
    auto copy=[&](ID3D11Buffer* source,UINT begin,UINT bytes,UINT binding,ComPtr<ID3D11Buffer>& out){
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=binding;
        auto hr=device->CreateBuffer(&desc,nullptr,out.GetAddressOf());if(FAILED(hr))return hr;
        const D3D11_BOX box{begin,0,0,begin+bytes,1,1};context->CopySubresourceRegion(out.Get(),0,0,0,0,source,0,&box);return S_OK;
    };
    HRESULT result = S_OK;
    const auto* repaired = part ? nullptr : &LooseRoundGeometry(device.Get(),bullet ? LooseRound::Revolver
        : shambler ? LooseRound::Shambler : LooseRound::Duplet);
    if (repaired && repaired->count) {
        copiedVertices = repaired->vertices;
        copiedIndices = repaired->indices;
        spec.indexCount = repaired->count;
    } else {
        result=copy(vertices.Get(),UINT(vertexBegin),vertexBytes,D3D11_BIND_VERTEX_BUFFER,copiedVertices);
        if(SUCCEEDED(result)){
            if(shambler){if(preparedShamblerDevice!=device.Get()||!shamblerIndices[part])return;copiedIndices=shamblerIndices[part];}
            else result=copy(indices.Get(),UINT(indexBegin),indexCount*2,D3D11_BIND_INDEX_BUFFER,copiedIndices);
        }
    }
    if(FAILED(result))return;
    CaptureOverrides overrides;overrides.vertices=copiedVertices.Get();overrides.indices=copiedIndices.Get();overrides.stride=32;overrides.indexFormat=DXGI_FORMAT_R16_UINT;
    asset->tessellated[part]=spec.preserveTessellation;
    asset->attempted|=1u<<part;result=asset->parts[part].Capture(device.Get(),context,spec,&overrides);
    if(SUCCEEDED(result))asset->ready|=1u<<part;
    VRPose::SetLooseReloadVisualReady(lifetime,identity,asset->ready==complete);
}
static void CaptureBigun(ID3D11DeviceContext1* context,const ViewmodelRasterParity& parity,unsigned eye,unsigned part){
    if(eye||part>1)return;
    std::uint64_t lifetime=0,vertexBegin=0,indexBegin=0;std::uintptr_t identity=0;
    if(!VRPose::GetBigunReloadCapture(part,&lifetime,&identity,&vertexBegin,&indexBegin))return;
    auto* asset=Find(lifetime,identity);
    if(!asset){
        if(last&&last->lifetime!=lifetime){assets.clear();last=nullptr;}
        std::unique_ptr<Asset> next(new(std::nothrow) Asset);if(!next)return;
        next->identity=identity;next->lifetime=lifetime;next->shell=true;next->bigun=true;asset=next.get();
        try{assets.push_back(std::move(next));}catch(const std::bad_alloc&){return;}last=asset;
    }
    if(!asset->bigun)return;
    if(asset->attempted&(1u<<part)){VRPose::SetLooseReloadVisualReady(lifetime,identity,asset->ready==3);return;}
    ViewmodelRasterParity::NativeCapture native(context,parity);
    ComPtr<ID3D11Device> owner;ComPtr<ID3D11Device1> device;context->GetDevice(owner.GetAddressOf());
    if(FAILED(owner.As(&device)))return;
    ComPtr<ID3D11Buffer> vb,ib;UINT stride=0,offset=0,indexOffset=0;DXGI_FORMAT format{};
    context->IAGetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&offset);context->IAGetIndexBuffer(ib.GetAddressOf(),&format,&indexOffset);
    if(!vb||!ib||stride!=32||format!=DXGI_FORMAT_R16_UINT)return;
    D3D11_BUFFER_DESC vd={},id={};vb->GetDesc(&vd);ib->GetDesc(&id);
    const UINT vertexBytes=(part?4u:142u)*32,indexCount=part?6u:522u,indexBytes=indexCount*2;
    if(vertexBegin>vd.ByteWidth||vertexBytes>vd.ByteWidth-vertexBegin||indexBegin>id.ByteWidth||indexBytes>id.ByteWidth-indexBegin)return;
    // Copy the incoming shell's measured packed range, not the loaded source
    // geometry. Native traces prove this source's shader/material bindings
    // match both incoming parts. This is acquisition-only GPU-to-GPU copying.
    auto copy=[&](ID3D11Buffer* source,UINT begin,UINT bytes,UINT binding,ComPtr<ID3D11Buffer>& out){
        D3D11_BUFFER_DESC desc={};desc.ByteWidth=bytes;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=binding;
        auto result=device->CreateBuffer(&desc,nullptr,out.GetAddressOf());if(FAILED(result))return result;
        const D3D11_BOX box{begin,0,0,begin+bytes,1,1};context->CopySubresourceRegion(out.Get(),0,0,0,0,source,0,&box);return S_OK;
    };
    ComPtr<ID3D11Buffer> vertices, indices;
    HRESULT result = S_OK;
    auto spec=AcquisitionProbe::Spec(0);spec.indexCount=indexCount;spec.vsConstants&=~(1u<<8);
    const auto* repaired = part ? nullptr : &LooseRoundGeometry(device.Get(),LooseRound::Bigun);
    if (repaired && repaired->count) {
        vertices = repaired->vertices;
        indices = repaired->indices;
        spec.indexCount = repaired->count;
    } else {
        result=copy(vb.Get(),UINT(vertexBegin),vertexBytes,D3D11_BIND_VERTEX_BUFFER,vertices);
        if(SUCCEEDED(result))result=copy(ib.Get(),UINT(indexBegin),indexBytes,D3D11_BIND_INDEX_BUFFER,indices);
    }
    if(FAILED(result))return;
    CaptureOverrides compact;compact.vertices=vertices.Get();compact.indices=indices.Get();compact.stride=32;compact.indexFormat=DXGI_FORMAT_R16_UINT;
    spec.instanceCapacity=ReloadPouchReserve::MaxCarrierSlots;
    asset->attempted|=1u<<part;result=asset->parts[part].Capture(device.Get(),context,spec,&compact);
    if(SUCCEEDED(result))asset->ready|=1u<<part;
    VRPose::SetLooseReloadVisualReady(lifetime,identity,asset->ready==3);
}
static ID3D11Buffer* HelsingReceiver(){return helsingReceiverIndices.Get();}
static ID3D11Buffer* FlameReceiver(){return flameReceiverIndices.Get();}
static HRESULT GeometryRange(ID3D11Device1* device,ID3D11DeviceContext1* context,unsigned slot,
    UINT start,INT base,ComPtr<ID3D11Buffer>& vertices,ComPtr<ID3D11Buffer>& indices,bool strip,bool bullpup,bool beltBox,bool vsv,bool tikhar,bool helsing,bool hellbreath,bool flame,bool aksu){
    // Exact native model ranges, bounded against the actual draw buffers.
    // AKSU has its own body range and spring mask; no receiver is replayed.
    static const UINT vertexCounts[10][3]={{7179,1845,360},{5699,1200,120},{4696,2040,320},{4961,384,350},{4688,1020,160},{6918,344,0},{3935,32,0},{1173,0,0},{13480,0,0},{5715,1845,360}},indexCounts[10][3]={{19221,7560,810},{16251,4320,180},{14562,8640,720},{12060,972,612},{13329,4320,360},{21948,1188,0},{10926,48,0},{4647,0,0},{40740,0,0},{13494,7560,810}};
    if(slot>=3||((hellbreath||flame)&&slot)||((tikhar||helsing)&&slot>=2)||base<0)return E_INVALIDARG;
    ComPtr<ID3D11Buffer> vb,ib;UINT stride=0,vbOffset=0,ibOffset=0;DXGI_FORMAT format{};
    context->IAGetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&vbOffset);context->IAGetIndexBuffer(ib.GetAddressOf(),&format,&ibOffset);
    if(!vb||!ib||stride!=32||format!=DXGI_FORMAT_R16_UINT)return E_INVALIDARG;
    D3D11_BUFFER_DESC vbDesc{},ibDesc{};vb->GetDesc(&vbDesc);ib->GetDesc(&ibDesc);
    const auto vertexBegin=static_cast<unsigned long long>(vbOffset)+static_cast<unsigned long long>(base)*32;
    const auto indexBegin=static_cast<unsigned long long>(ibOffset)+static_cast<unsigned long long>(start)*2;
    const UINT vertexBytes=vertexCounts[aksu?9:flame?8:hellbreath?7:helsing?6:tikhar?5:vsv?4:beltBox?3:bullpup?2:strip?1:0][slot]*32,indexBytes=indexCounts[aksu?9:flame?8:hellbreath?7:helsing?6:tikhar?5:vsv?4:beltBox?3:bullpup?2:strip?1:0][slot]*2;
    if(vertexBegin>vbDesc.ByteWidth||vertexBytes>vbDesc.ByteWidth-vertexBegin
        ||indexBegin>ibDesc.ByteWidth||indexBytes>ibDesc.ByteWidth-indexBegin)return E_INVALIDARG;
    auto copy=[&](ID3D11Buffer* source,UINT begin,UINT bytes,UINT binding,ComPtr<ID3D11Buffer>& out){
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=binding;
        auto result=device->CreateBuffer(&desc,nullptr,out.GetAddressOf());if(FAILED(result))return result;
        const D3D11_BOX box{begin,0,0,begin+bytes,1,1};context->CopySubresourceRegion(out.Get(),0,0,0,0,source,0,&box);return S_OK;
    };
    auto result=copy(vb.Get(),UINT(vertexBegin),vertexBytes,D3D11_BIND_VERTEX_BUFFER,vertices);
    if(FAILED(result))return result;
    if(!slot){if(aksu){if(!aksuSpringIndices||preparedAKSUDevice!=device)return E_PENDING;indices=aksuSpringIndices;}else if(flame){if(!flameIndices||preparedFlameDevice!=device)return E_PENDING;indices=flameIndices;}else if(hellbreath){if(!hellbreathIndices||preparedHellbreathDevice!=device)return E_PENDING;indices=hellbreathIndices;}else if(helsing){if(!helsingIndices||preparedHelsingDevice!=device)return E_PENDING;indices=helsingIndices;}else if(tikhar){if(!tikharIndices||preparedTikharDevice!=device)return E_PENDING;indices=tikharIndices;}else if(vsv){if(!vsvIndices||preparedVSVDevice!=device)return E_PENDING;indices=vsvIndices;}else if(beltBox){if(!beltBoxIndices||preparedBeltBoxDevice!=device)return E_PENDING;indices=beltBoxIndices;}else if(bullpup){if(!bullpupIndices||preparedBullpupDevice!=device)return E_PENDING;indices=bullpupIndices;}else if(strip){if(!stripIndices||preparedStripDevice!=device)return E_PENDING;indices=stripIndices;}
        else {if(!springIndices||preparedDevice!=device)return E_PENDING;indices=springIndices;}return S_OK;}
    return copy(ib.Get(),UINT(indexBegin),indexBytes,D3D11_BIND_INDEX_BUFFER,indices);
}
static void Capture(ID3D11DeviceContext1* context,const ViewmodelRasterParity& parity,unsigned indices,unsigned eye,
    UINT startIndex,INT baseVertex,UINT startInstance,std::uint64_t vertex=0,std::uint64_t pixel=0){
    // A lowering Shambler can leave a same-frame receipt while Helsing is
    // already drawing. The actual shader identifies which 48-index pass owns it.
    if(indices==1056||indices==6840||indices==4176||(indices==48&&vertex==0x03065006306540D5ull&&pixel==0xC60F5D5B4F618297ull)){CaptureShell(context,parity,eye,startIndex,baseVertex,startInstance,indices==48?1:0);return;}
    if(indices==48&&(vertex!=0x9420C1D720E7C3B8ull||pixel!=0xC60F5D5B4F618297ull))return;
    unsigned slot=3;std::uint64_t lifetime=0;std::uintptr_t identity=0;bool strip=false,bullpup=false,beltBox=false,vsv=false,tikhar=false,helsing=false,hellbreath=false,flame=false,aksu=false;
    // Shared index counts cannot identify a weapon: qualify from the current
    // coherent native palette receipt, then choose its exact family geometry.
    if(eye||startInstance||!VRPose::GetReloadContentsDrawIdentity(indices,&slot,&lifetime,&identity,&strip,&bullpup,&beltBox,&vsv,&tikhar,&helsing,&hellbreath,&flame,&aksu)
        ||(aksu?!aksuSpringIndices:flame?!flameIndices:hellbreath?!hellbreathIndices:helsing?!helsingIndices:tikhar?!tikharIndices:vsv?!vsvIndices:beltBox?!beltBoxIndices:bullpup?!bullpupIndices:strip?!stripIndices:!springIndices))return;
    auto* asset=Find(lifetime,identity);
    if(!asset){
        if(last&&last->lifetime!=lifetime){assets.clear();last=nullptr;}
        std::unique_ptr<Asset> next(new(std::nothrow) Asset);if(!next)return;
        next->identity=identity;next->lifetime=lifetime;next->strip=strip;next->bullpup=bullpup;next->beltBox=beltBox;next->vsv=vsv;next->tikhar=tikhar;next->helsing=helsing;next->hellbreath=hellbreath;next->flame=flame;next->aksu=aksu;asset=next.get();
        try{assets.push_back(std::move(next));}catch(const std::bad_alloc&){return;}last=asset;
    }
    if(asset->attempted&(1u<<slot)){
        // Market streams several placeholder material sets after equipping the
        // flamethrower. Follow the qualified receiver draw as its textures resolve.
        if(flame&&(asset->ready&1)&&sBoundPSSRVs[0]&&sBoundPSSRVs[1]&&sBoundPSSRVs[2]
            &&(asset->flameMaterial[0]!=sBoundPSSRVs[0]||asset->flameMaterial[1]!=sBoundPSSRVs[1]
                ||asset->flameMaterial[2]!=sBoundPSSRVs[2])){
            MaterialInput materials[16]{};
            for(unsigned i=0;i<3;++i)materials[i].view=sBoundPSSRVs[i];
            auto& pass=asset->parts[0];
            if(SUCCEEDED(pass.RefreshMaterials(preparedFlameDevice,context,materials))){
                for(unsigned i=0;i<3;++i)asset->flameMaterial[i]=materials[i].view;
                if(asset->tessellated[0]){
                    ComPtr<ID3D11ShaderResourceView> bump;
                    context->DSGetShaderResources(0,1,bump.GetAddressOf());
                    if(bump)pass.RefreshDomainMaterial(context,0,bump.Get());
                }
            }
        }
        VRPose::SetReloadContentsVisualReady(lifetime,identity,asset->ready);
        return;
    }
    asset->attempted|=1u<<slot;
    ViewmodelRasterParity::NativeCapture native(context,parity);
    ComPtr<ID3D11Device> base;ComPtr<ID3D11Device1> device;context->GetDevice(base.GetAddressOf());
    auto result=base.As(&device);
    if(SUCCEEDED(result)){
        if(slot&&(strip||bullpup||vsv||(!beltBox&&!tikhar&&!helsing&&!hellbreath&&!flame)))PrepareBrassColor(device.Get());
        auto spec=AcquisitionProbe::Spec(0);spec.indexCount=slot?indices:flame?FlameIndexCount:hellbreath?HellbreathIndexCount:helsing?HelsingIndexCount:tikhar?TikharIndexCount:vsv?VSVIndexCount:beltBox?BeltBoxIndexCount:bullpup?BullpupIndexCount:strip?StripIndexCount:SpringIndexCount;
        spec.instanceCapacity=ReloadPouchReserve::MaxCarrierSlots;
        // The exact rigid Tikhar, Helsing and Abzats parts have no VS b8.
        if(((tikhar||helsing)&&slot==1)||(beltBox&&slot==2))spec.vsConstants&=~(1u<<8);
        // VSV tips and the Abzats box use the detailed pair also used by
        // their cartridges. The body can use either measured surface pair.
        const unsigned surfacePart=(vsv||beltBox)&&slot==2?1u:slot;
        const unsigned surfaces=surfacePart==1||tikhar||helsing||hellbreath||flame
            ?DetailedSurface:(bullpup||beltBox)&&slot==0?RootSurface|DetailedSurface:RootSurface;
        if(surfacePart<2&&!ConfigureSurface(context,spec,surfaces))return;
        asset->tessellated[slot]=spec.preserveTessellation;
        ComPtr<ID3D11Buffer> vertices,indexBuffer;
        result=GeometryRange(device.Get(),context,slot,startIndex,baseVertex,vertices,indexBuffer,strip,bullpup,beltBox,vsv,tikhar,helsing,hellbreath,flame,aksu);
        if(SUCCEEDED(result)){
            CaptureOverrides compact;compact.vertices=vertices.Get();compact.indices=indexBuffer.Get();
            compact.stride=32;compact.indexFormat=DXGI_FORMAT_R16_UINT;
            result=asset->parts[slot].Capture(device.Get(),context,spec,&compact);
        }
    }
    if(SUCCEEDED(result)){
        asset->ready|=1u<<slot;
        if(flame)for(unsigned i=0;i<3;++i)asset->flameMaterial[i]=sBoundPSSRVs[i];
    }
    VRPose::SetReloadContentsVisualReady(lifetime,identity,asset->ready);
}
static bool Replay(ID3D11DeviceContext1* context,const ReloadMagazineAppearance::Snapshot& appearance,
    const EyeBindings (&eyes)[2],unsigned eyeCount,bool reflected=false){
    const auto* asset=Find(appearance.lifetime,appearance.asset);
    if(!asset||asset->shell!=appearance.shell||asset->bullet!=appearance.bullet||asset->ready!=ReloadMagazineAppearance::RequiredMask(appearance)
        ||appearance.mask!=ReloadMagazineAppearance::RequiredMask(appearance)||asset->strip!=appearance.strip||asset->bullpup!=appearance.bullpup||asset->beltBox!=appearance.beltBox||asset->vsv!=appearance.vsv||asset->shambler!=appearance.shambler||asset->tikhar!=appearance.tikhar||asset->helsing!=appearance.helsing||asset->hellbreath!=appearance.hellbreath||asset->bigun!=appearance.bigun||asset->flame!=appearance.flame||asset->aksu!=appearance.aksu)return false;
    auto* mutableAsset=last;
    const unsigned count=eyes[0].instanceCount;
    if(!count||count>ReloadPouchReserve::MaxCarrierSlots)return false;
    for(unsigned slot=0;slot<((appearance.hellbreath||appearance.flame)?1u:(appearance.helsing||appearance.shambler||appearance.bigun||appearance.tikhar)?2u:appearance.shell?1u:3u);++slot){
        float instances[ReloadPouchReserve::MaxCarrierSlots][16];
        for(unsigned i=0;i<count;++i){
            auto& instance=instances[i];
            memcpy(instance,eyes[0].instance+16*i,12*sizeof(float));
            if(appearance.beltBox&&slot==2)MountMultiply(instance,ManualReloadAbzats::BoxBridge(),instance);
            memcpy(instance+12,appearance.material[slot],4*sizeof(float));
        }
        EyeBindings partEyes[2]={eyes[0],eyes[1]};for(auto& eye:partEyes){eye.instance=instances[0];
            if(asset->tessellated[slot])eye.dsConstants[1]=eye.vsConstants[1];}
        auto& pass=mutableAsset->parts[slot];
        const bool rigid=appearance.bigun||((appearance.tikhar||appearance.helsing)&&slot==1)
            ||(appearance.beltBox&&slot==2);
        if(!rigid){
            const float* palette=appearance.palette[slot];
            float sharedPalette[ReloadMagazineAppearance::PaletteFloats];
            if(count>1){
                // Native skinning indexes cb8 with InstanceID * sbones_istep.x.
                // All copies of this weapon part use the same cartridge pose.
                memcpy(sharedPalette,palette,sizeof(sharedPalette));
                sharedPalette[0]=0;
                palette=sharedPalette;
            }
            if(!pass.UploadSharedVSConstant(context,8,palette,sizeof(sharedPalette)))return false;
        }
        if(!pass.ReplayEyes(context,partEyes,eyeCount,0,0,slot&&appearance.military?brassColor.Get():nullptr,reflected))return false;
    }
    return true;
}
}

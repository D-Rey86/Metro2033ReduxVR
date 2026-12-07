#pragma once
#include "NativeVisualAcquisition.h"
#include "NativeVisualPipelineRecipe.h"
#include "NativeVisualMaterialArchive.h"
#include "NativeVisualGauge.h"
#include <memory>
#include <new>

namespace NativeVisualReplay {
// Selected archive mask, using the existing native material adapters.
// Healthy body and lens only; damage overlays are not yet reproduced.
// All bindings are made inside private State/Scope. No game draw, camera,
// lighting, output surface or animated pose is captured to construct these passes.
class CachedGasMask {
    Pass parts_[2];
    ComPtr<ID3D11ShaderResourceView> glass_[2];
    ComPtr<ID3D11Buffer> stowed_[2];
    // Immutable authored palette. Every animation update starts here, retaining
    // the canonical root and all non-bone payload; never accumulate transforms.
    bool ready_=false;
    static HRESULT Bytes(const wchar_t* path,std::vector<unsigned char>& out,UINT exact=0) {
        if(!path)return E_INVALIDARG;
        FILE*f=nullptr;if(_wfopen_s(&f,path,L"rb")||!f)return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        if(fseek(f,0,SEEK_END)){fclose(f);return E_FAIL;}
        const long length=ftell(f);
        if(length<=0||length>1048576||(exact&&length!=long(exact))||fseek(f,0,SEEK_SET)){
            fclose(f);return E_INVALIDARG;
        }
        try {out.resize(size_t(length));}catch(const std::bad_alloc&){fclose(f);return E_OUTOFMEMORY;}
        const bool ok=fread(out.data(),1,out.size(),f)==out.size();fclose(f);return ok?S_OK:E_FAIL;
    }
    static HRESULT Buffer(ID3D11Device1*d,const std::vector<unsigned char>&bytes,UINT bind,
        ComPtr<ID3D11Buffer>&out) {
        D3D11_BUFFER_DESC desc={};desc.ByteWidth=UINT(bytes.size());desc.Usage=D3D11_USAGE_DEFAULT;
        desc.BindFlags=bind;D3D11_SUBRESOURCE_DATA data={};data.pSysMem=bytes.data();
        return d->CreateBuffer(&desc,&data,out.GetAddressOf());
    }
    static bool Path(wchar_t (&out)[MAX_PATH],const wchar_t* root,const wchar_t* name) {
        return root&&name&&swprintf_s(out,L"%s\\%s",root,name)>=0;
    }
    HRESULT Part(ID3D11Device1*d,ID3D11DeviceContext1*c,unsigned slot,const wchar_t* geometry,
        const wchar_t* shaders,const wchar_t* recipes) {
        static const wchar_t* names[]={L"body",L"glass"};
        static const wchar_t* pixels[]={L"C60F5D5B4F618297",L"631AAC8352FD0AEE",L"AE44CA1E2081CDAE",
            L"62476B887061B62E",L"631AAC8352FD0AEE",L"AAC376CA15A8A7B4"};
        static const UINT vertices[]={1821,76};
        auto spec=AcquisitionProbe::Spec(slot); spec.indexCount=slot==0?5706:216;
        if(slot==1){spec.materialTextures&=~1u;spec.liveTextures|=1u;}
        wchar_t root[MAX_PATH],path[MAX_PATH],name[96];
        if(!Path(root,geometry,names[slot]))return E_INVALIDARG;
        std::vector<unsigned char>bytes,vsBytes;
        HRESULT hr;ComPtr<ID3D11Buffer>vb,ib;
        if(!Path(path,root,L"vertices.bin"))return E_INVALIDARG;
        hr=Bytes(path,bytes,vertices[slot]*32);if(FAILED(hr))return hr;
        hr=Buffer(d,bytes,D3D11_BIND_VERTEX_BUFFER,vb);if(FAILED(hr))return hr;
        if(!Path(path,root,L"indices.bin"))return E_INVALIDARG;
        hr=Bytes(path,bytes,spec.indexCount*4);if(FAILED(hr))return hr;
        for(UINT i=0;i<spec.indexCount;++i){UINT index;memcpy(&index,bytes.data()+i*4,4);
            if(index>=vertices[slot])return E_INVALIDARG;}
        hr=Buffer(d,bytes,D3D11_BIND_INDEX_BUFFER,ib);if(FAILED(hr))return hr;
        if(!Path(path,root,L"vertex-shader.bin"))return E_INVALIDARG;
        hr=Bytes(path,vsBytes);if(FAILED(hr))return hr;
        ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;ComPtr<ID3D11InputLayout>layout;
        hr=d->CreateVertexShader(vsBytes.data(),vsBytes.size(),nullptr,vs.GetAddressOf());if(FAILED(hr))return hr;
        swprintf_s(name,L"vr_native_visual_shader_%s.bin",pixels[slot]);
        if(!Path(path,shaders,name))return E_INVALIDARG;
        hr=Bytes(path,bytes);if(FAILED(hr))return hr;
        hr=d->CreatePixelShader(bytes.data(),bytes.size(),nullptr,ps.GetAddressOf());if(FAILED(hr))return hr;
        // Exact eleven-element layout audited across all six original passes.
        const D3D11_INPUT_ELEMENT_DESC elements[]={
            {"POSITION",0,DXGI_FORMAT_R16G16B16A16_SINT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,8,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TANGENT",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BINORMAL",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BONES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"WEIGHTS",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R16G16_SINT,0,28,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"xform",0,DXGI_FORMAT_R32G32B32A32_FLOAT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"xform",1,DXGI_FORMAT_R32G32B32A32_FLOAT,1,16,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"xform",2,DXGI_FORMAT_R32G32B32A32_FLOAT,1,32,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"xform",3,DXGI_FORMAT_R32G32B32A32_FLOAT,1,48,D3D11_INPUT_PER_INSTANCE_DATA,1}};
        hr=d->CreateInputLayout(elements,11,vsBytes.data(),vsBytes.size(),layout.GetAddressOf());if(FAILED(hr))return hr;
        swprintf_s(name,L"native_charger_pipeline_%u.bin",slot);
        if(!Path(path,recipes,name))return E_INVALIDARG;
        hr=Bytes(path,bytes,sizeof(PipelineRecipe));if(FAILED(hr))return hr;
        PipelineRecipe recipe;memcpy(&recipe,bytes.data(),sizeof(recipe));
        if(!ValidPipelineRecipe(recipe)||recipe.slot!=slot||recipe.samplerMask!=spec.samplers)return E_INVALIDARG;
        ComPtr<ID3D11RasterizerState>raster;ComPtr<ID3D11BlendState>blend;ComPtr<ID3D11DepthStencilState>depth;
        if(recipe.rasterPresent){hr=d->CreateRasterizerState(&recipe.raster,raster.GetAddressOf());if(FAILED(hr))return hr;}
        if(recipe.blendPresent){hr=d->CreateBlendState(&recipe.blend,blend.GetAddressOf());if(FAILED(hr))return hr;}
        if(recipe.depthPresent){hr=d->CreateDepthStencilState(&recipe.depth,depth.GetAddressOf());if(FAILED(hr))return hr;}
        ComPtr<ID3D11SamplerState>samplers[16];ComPtr<ID3D11ShaderResourceView>textures[16];
        for(UINT i=0;i<16;++i){
            if(recipe.samplerPresent&(1u<<i)){
                hr=d->CreateSamplerState(&recipe.samplers[i],samplers[i].GetAddressOf());if(FAILED(hr))return hr;}
            if(spec.materialTextures&(1u<<i)){
                if(i==2){
                    // Native detail input has a neutral 0.5 baseline; mask has no detail-map dependency.
                    const unsigned char neutral[4]={128,128,128,255};
                    D3D11_TEXTURE2D_DESC td={};td.Width=td.Height=td.MipLevels=td.ArraySize=1;
                    td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;
                    td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
                    D3D11_SUBRESOURCE_DATA initial={neutral,4,4};ComPtr<ID3D11Texture2D> texture;
                    hr=d->CreateTexture2D(&td,&initial,texture.GetAddressOf());if(FAILED(hr))return hr;
                    hr=d->CreateShaderResourceView(texture.Get(),nullptr,textures[i].GetAddressOf());if(FAILED(hr))return hr;
                }else{
                    const wchar_t*file=slot==1?L"glass.dds":i==0?L"albedo.dds":L"bump.dds";
                    if(!Path(path,geometry,file))return E_INVALIDARG;
                    hr=DirectX::CreateDDSTextureFromFileEx(d,path,0,D3D11_USAGE_DEFAULT,
                        D3D11_BIND_SHADER_RESOURCE,0,0,DirectX::DDS_LOADER_DEFAULT,nullptr,textures[i].GetAddressOf(),nullptr);
                    if(FAILED(hr))return hr;
                }
            }
        }
        ComPtr<ID3D11Buffer>vcs[14],pcs[14];
        // Measured whole native CB sizes. All live slots MUST be supplied fresh
        // before Replay; initial zeros are never valid camera/light content.
        const UINT sizes[14]={0,352,192,272,0,64,0,0,3856,0,0,0,256,0};
        for(UINT stage=0;stage<2;++stage)for(UINT i=0;i<14;++i){
            const UINT mask=stage?spec.psConstants:spec.vsConstants;
            const UINT live=stage?spec.livePSConstants:spec.liveVSConstants;
            if(!(mask&(1u<<i)))continue;
            if(!sizes[i])return E_INVALIDARG;
            if(live&(1u<<i))bytes.assign(sizes[i],0);
            else {
                swprintf_s(name,L"cb%u.bin",i);if(!Path(path,root,name))return E_INVALIDARG;
                hr=Bytes(path,bytes,sizes[i]);if(FAILED(hr))return hr;
            }

            hr=Buffer(d,bytes,D3D11_BIND_CONSTANT_BUFFER,stage?pcs[i]:vcs[i]);if(FAILED(hr))return hr;
        }
        State bootstrap;hr=bootstrap.Create(d);if(FAILED(hr))return hr;
        Scope privateBindings(c,bootstrap);if(!privateBindings.Active())return E_FAIL;
        c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ID3D11Buffer*b=vb.Get();UINT stride=32,offset=0;c->IASetVertexBuffers(0,1,&b,&stride,&offset);
        c->IASetIndexBuffer(ib.Get(),DXGI_FORMAT_R32_UINT,0);
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);
        for(UINT i=0;i<14;++i){
            if(vcs[i]){b=vcs[i].Get();c->VSSetConstantBuffers(i,1,&b);}
            if(pcs[i]){b=pcs[i].Get();c->PSSetConstantBuffers(i,1,&b);}
        }
        for(UINT i=0;i<16;++i){
            if(textures[i]){auto*t=textures[i].Get();c->PSSetShaderResources(i,1,&t);}
            if(samplers[i]){auto*s=samplers[i].Get();c->PSSetSamplers(i,1,&s);}
        }
        c->RSSetState(raster.Get());c->OMSetBlendState(blend.Get(),recipe.blendFactor,recipe.sampleMask);
        c->OMSetDepthStencilState(depth.Get(),recipe.stencilRef);
        return parts_[slot].Capture(d,c,spec);
    }
public:
    // New candidate per attempt; never publish partially initialized parts.
    static HRESULT Load(ID3D11Device1*d,ID3D11DeviceContext1*c,const wchar_t*geometry,
        const wchar_t*shaders,const wchar_t*recipes,const wchar_t*materials,std::unique_ptr<CachedGasMask>&out) {
        if(!d||!c||!geometry||!shaders||!recipes||!materials
            ||c->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return E_INVALIDARG;
        ComPtr<ID3D11Device>owner,canonical;c->GetDevice(owner.GetAddressOf());
        if(FAILED(d->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))||owner.Get()!=canonical.Get())return E_INVALIDARG;
        try {
            std::unique_ptr<CachedGasMask>candidate(new CachedGasMask);
            for(unsigned i=0;i<2;++i){const HRESULT hr=candidate->Part(d,c,i,geometry,shaders,recipes);
                if(FAILED(hr))return hr;}
            for(unsigned i=0;i<2;++i){
                wchar_t path[MAX_PATH];
                if(!Path(path,geometry,i?L"glass-cracked.dds":L"glass.dds"))return E_INVALIDARG;
                const HRESULT hr=DirectX::CreateDDSTextureFromFileEx(d,path,0,D3D11_USAGE_DEFAULT,
                    D3D11_BIND_SHADER_RESOURCE,0,0,DirectX::DDS_LOADER_DEFAULT,nullptr,
                    candidate->glass_[i].GetAddressOf(),nullptr);
                if(FAILED(hr))return hr;
            }
            candidate->ready_=true;out=std::move(candidate);return S_OK;
        }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}
    }
    Pass* ForReplay(unsigned slot){return ready_&&slot<2?&parts_[slot]:nullptr;}
    ID3D11ShaderResourceView* Glass(bool cracked)const{return glass_[cracked?1:0].Get();}
    HRESULT LoadStowed(ID3D11Device1* device,const wchar_t* root){
        constexpr const wchar_t* names[]={L"stowed-mask-body.bin",L"stowed-mask-glass.bin"};
        constexpr UINT sizes[]={1821*32,76*32};
        ComPtr<ID3D11Buffer> buffers[2];
        for(unsigned i=0;i<2;++i){
            wchar_t path[MAX_PATH];
            if(!Path(path,root,names[i]))return E_INVALIDARG;
            std::vector<unsigned char> bytes;
            auto result=Bytes(path,bytes,sizes[i]);
            if(FAILED(result))return result;
            result=Buffer(device,bytes,D3D11_BIND_VERTEX_BUFFER,buffers[i]);
            if(FAILED(result))return result;
        }
        for(unsigned i=0;i<2;++i)stowed_[i]=std::move(buffers[i]);
        return S_OK;
    }
    ID3D11Buffer* StowedVertices(unsigned slot)const{return stowed_[slot].Get();}
};
}

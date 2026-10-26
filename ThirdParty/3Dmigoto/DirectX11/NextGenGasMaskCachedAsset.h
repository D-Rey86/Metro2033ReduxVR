#pragma once
#include "NativeGasMaskCachedAsset.h"
#include "NextGenInstanceFormat.h"

#if defined(METRO_NEXTGEN_EXPERIMENTAL)
namespace NativeVisualReplay {
// Approved stored mask geometry/materials with the measured native Next-Gen
// body, glass-color and glass-normal shaders. Cold acquisition only: no game
// snapshots, new output surfaces, camera, per-frame searches or readbacks.
class NextGenCachedGasMask {
    Pass parts_[3];
    ComPtr<ID3D11Buffer> vertices_[2],indices_[2];
    ComPtr<ID3D11ShaderResourceView> body_[3],glass_[2],glassDetail_;
    bool ready_=false;
    static HRESULT Buffer(ID3D11Device1*d,const void*bytes,UINT size,UINT bind,
        bool immutable,ComPtr<ID3D11Buffer>&out){
        D3D11_BUFFER_DESC desc={};desc.ByteWidth=size;desc.BindFlags=bind;
        desc.Usage=immutable?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA initial={};initial.pSysMem=bytes;
        return d->CreateBuffer(&desc,&initial,out.GetAddressOf());
    }
    static HRESULT File(const wchar_t*root,const wchar_t*name,
        std::vector<unsigned char>&bytes,UINT size=0){
        wchar_t path[MAX_PATH];if(!CachedGasMask::Path(path,root,name))return E_INVALIDARG;
        return CachedGasMask::Bytes(path,bytes,size);
    }
    HRESULT Geometry(ID3D11Device1*d,const wchar_t*root,unsigned part,UINT vertices=0,UINT indices=0){
        const UINT count=vertices?vertices:(part?76:1821),indexCount=indices?indices:(part?216:5706);
        wchar_t path[MAX_PATH];if(!CachedGasMask::Path(path,root,part?L"glass":L"body"))return E_INVALIDARG;
        std::vector<unsigned char>bytes;HRESULT hr=File(path,L"vertices.bin",bytes,count*32);
        if(FAILED(hr))return hr;
        // The fixed identity palettes below are admitted only for the measured
        // all-bone0 stored mesh, including zero-weight indices and exact sums.
        for(UINT i=0;i<count;++i){const auto*v=bytes.data()+i*32;unsigned sum=0;
            for(unsigned j=0;j<4;++j){if(v[20+j])return E_INVALIDARG;sum+=v[24+j];}
            if(sum!=255)return E_INVALIDARG;
        }
        hr=Buffer(d,bytes.data(),UINT(bytes.size()),D3D11_BIND_VERTEX_BUFFER,true,vertices_[part]);
        if(FAILED(hr))return hr;
        hr=File(path,L"indices.bin",bytes,indexCount*4);if(FAILED(hr))return hr;
        for(UINT i=0;i<indexCount;++i){UINT index;memcpy(&index,bytes.data()+i*4,4);if(index>=count)return E_INVALIDARG;}
        return Buffer(d,bytes.data(),UINT(bytes.size()),D3D11_BIND_INDEX_BUFFER,true,indices_[part]);
    }
    HRESULT Textures(ID3D11Device1*d,const wchar_t*geometry,const wchar_t*native,bool opaqueOnly=false){
        const wchar_t* names[]={L"albedo.dds",L"bump.dds",L"glass.dds",L"glass-cracked.dds"};
        for(unsigned i=0;i<(opaqueOnly?2u:4u);++i){wchar_t path[MAX_PATH];
            if(!CachedGasMask::Path(path,geometry,names[i]))return E_INVALIDARG;
            const HRESULT hr=DirectX::CreateDDSTextureFromFileEx(d,path,0,D3D11_USAGE_DEFAULT,
                D3D11_BIND_SHADER_RESOURCE,0,0,DirectX::DDS_LOADER_DEFAULT,nullptr,
                i<2?body_[i].GetAddressOf():glass_[i-2].GetAddressOf(),nullptr);
            if(FAILED(hr))return hr;
        }
        // Preserve the approved stored model's neutral detail input and its
        // authored CB5; first-person assembly parameters are a different asset.
        const unsigned char neutral[]={128,128,128,255};D3D11_TEXTURE2D_DESC td={};
        td.Width=td.Height=td.MipLevels=td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA initial={neutral,4,4};ComPtr<ID3D11Texture2D> texture;
        HRESULT hr=d->CreateTexture2D(&td,&initial,texture.GetAddressOf());if(FAILED(hr))return hr;
        hr=d->CreateShaderResourceView(texture.Get(),nullptr,body_[2].GetAddressOf());if(FAILED(hr))return hr;
        if(opaqueOnly)return S_OK;
        wchar_t path[MAX_PATH];if(!CachedGasMask::Path(path,native,L"glass-detail.bin"))return E_INVALIDARG;
        return ReadMaterialArchive(d,path,glassDetail_)?S_OK:E_FAIL;
    }
    HRESULT Part(ID3D11Device1*d,ID3D11DeviceContext1*c,unsigned part,
        const wchar_t*geometry,const wchar_t*native,UINT rigidIndices=0){
        const wchar_t*names[]={L"body",L"glass",L"glass-normal"};
        PassSpec spec;spec.instanceBytes=112;spec.phase=part+1;spec.indexCount=rigidIndices?rigidIndices:(part?216:5706);
        spec.outputCount=part==0?4:part==1?2:1;
        spec.vsConstants=spec.liveVSConstants=1u<<1;spec.psConstants=spec.livePSConstants=1u<<2;
        spec.liveTextures=part==0?15:part==1?7:3;
        spec.samplers=part==0?34:part==1?68:130;
        if(!part){spec.vsConstants|=(1u<<5)|(1u<<8)|(1u<<13);
            spec.psConstants|=(1u<<1)|(1u<<5);spec.livePSConstants|=1u<<1;}
        wchar_t name[96],path[MAX_PATH];std::vector<unsigned char>bytes,vsBytes;
        swprintf_s(name,L"%s-vs.bin",names[part]);HRESULT hr=File(native,name,vsBytes);if(FAILED(hr))return hr;
        ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;ComPtr<ID3D11InputLayout>layout;
        hr=d->CreateVertexShader(vsBytes.data(),vsBytes.size(),nullptr,vs.GetAddressOf());if(FAILED(hr))return hr;
        swprintf_s(name,L"%s-ps.bin",names[part]);hr=File(native,name,bytes);if(FAILED(hr))return hr;
        hr=d->CreatePixelShader(bytes.data(),bytes.size(),nullptr,ps.GetAddressOf());if(FAILED(hr))return hr;
        D3D11_INPUT_ELEMENT_DESC elements[]={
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
            {"xform",3,DXGI_FORMAT_R32G32B32A32_FLOAT,1,48,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"xform",4,DXGI_FORMAT_R32G32B32A32_FLOAT,1,64,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"xform",5,DXGI_FORMAT_R32G32B32A32_FLOAT,1,80,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"xform",6,DXGI_FORMAT_R32G32B32A32_FLOAT,1,96,D3D11_INPUT_PER_INSTANCE_DATA,1}};
        hr=d->CreateInputLayout(elements,14,vsBytes.data(),vsBytes.size(),layout.GetAddressOf());if(FAILED(hr))return hr;
        swprintf_s(name,L"%s-pipeline.bin",names[part]);hr=File(native,name,bytes,sizeof(PipelineRecipe));if(FAILED(hr))return hr;
        PipelineRecipe recipe;memcpy(&recipe,bytes.data(),sizeof(recipe));
        if(!ValidPipelineRecipe(recipe)||recipe.slot!=part||recipe.samplerMask!=spec.samplers
            ||recipe.samplerPresent!=spec.samplers)return E_INVALIDARG;
        ComPtr<ID3D11RasterizerState>raster;ComPtr<ID3D11BlendState>blend;ComPtr<ID3D11DepthStencilState>depth;
        if(recipe.rasterPresent){hr=d->CreateRasterizerState(&recipe.raster,raster.GetAddressOf());if(FAILED(hr))return hr;}
        if(recipe.blendPresent){hr=d->CreateBlendState(&recipe.blend,blend.GetAddressOf());if(FAILED(hr))return hr;}
        if(recipe.depthPresent){hr=d->CreateDepthStencilState(&recipe.depth,depth.GetAddressOf());if(FAILED(hr))return hr;}
        ComPtr<ID3D11SamplerState>samplers[16];
        for(unsigned i=0;i<16;++i)if(spec.samplers&(1u<<i)){
            hr=d->CreateSamplerState(&recipe.samplers[i],samplers[i].GetAddressOf());if(FAILED(hr))return hr;}
        ComPtr<ID3D11Buffer>camera,screen,material,palette,previous;
        unsigned char zeros[512]={};hr=Buffer(d,zeros,512,D3D11_BIND_CONSTANT_BUFFER,false,camera);if(FAILED(hr))return hr;
        hr=Buffer(d,zeros,192,D3D11_BIND_CONSTANT_BUFFER,false,screen);if(FAILED(hr))return hr;
        if(!part){
            if(!CachedGasMask::Path(path,geometry,L"body"))return E_INVALIDARG;
            hr=File(path,L"cb5.bin",bytes,64);if(FAILED(hr))return hr;
            hr=Buffer(d,bytes.data(),64,D3D11_BIND_CONSTANT_BUFFER,false,material);if(FAILED(hr))return hr;
            hr=File(path,L"cb8.bin",bytes,3856);if(FAILED(hr))return hr;
            const float identity[12]={1,0,0,0,0,1,0,0,0,0,1,0};
            if(memcmp(bytes.data()+16,identity,sizeof(identity)))return E_INVALIDARG;
            hr=Buffer(d,bytes.data(),3856,D3D11_BIND_CONSTANT_BUFFER,false,palette);if(FAILED(hr))return hr;
            // The selected native VS indexes row3 for previous bone0. Its
            // prefix is unused at SV_InstanceID0 with this admitted mesh.
            std::vector<unsigned char>old(3888,0);memcpy(old.data()+48,identity,sizeof(identity));
            hr=Buffer(d,old.data(),3888,D3D11_BIND_CONSTANT_BUFFER,false,previous);if(FAILED(hr))return hr;
        }
        State bootstrap;hr=bootstrap.Create(d);if(FAILED(hr))return hr;
        Scope bindings(c,bootstrap);if(!bindings.Active())return E_FAIL;
        c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);
        ID3D11Buffer*b=camera.Get();c->VSSetConstantBuffers(1,1,&b);
        if(!part){c->PSSetConstantBuffers(1,1,&b);b=material.Get();c->VSSetConstantBuffers(5,1,&b);c->PSSetConstantBuffers(5,1,&b);
            b=palette.Get();c->VSSetConstantBuffers(8,1,&b);b=previous.Get();c->VSSetConstantBuffers(13,1,&b);}
        b=screen.Get();c->PSSetConstantBuffers(2,1,&b);
        for(unsigned i=0;i<16;++i)if(samplers[i]){auto*s=samplers[i].Get();c->PSSetSamplers(i,1,&s);}
        c->RSSetState(raster.Get());c->OMSetBlendState(blend.Get(),recipe.blendFactor,recipe.sampleMask);
        c->OMSetDepthStencilState(depth.Get(),recipe.stencilRef);
        CaptureOverrides shared;shared.retainImmutableGeometry=true;
        shared.vertices=vertices_[part?1:0].Get();shared.indices=indices_[part?1:0].Get();
        shared.stride=32;shared.indexFormat=DXGI_FORMAT_R32_UINT;
        hr=parts_[part].Capture(d,c,spec,&shared);if(FAILED(hr))return hr;
        return !part&&!parts_[part].ShareTemporalSurfaceConstant5(c)?E_FAIL:S_OK;
    }
public:
    static HRESULT LoadLighter(ID3D11Device1*d,ID3D11DeviceContext1*c,const wchar_t*geometry,
        const wchar_t*native,std::unique_ptr<NextGenCachedGasMask>&out){
        if(!d||!c||!geometry||!native||c->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return E_INVALIDARG;
        ComPtr<ID3D11Device>owner,canonical;c->GetDevice(owner.GetAddressOf());
        if(FAILED(d->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))||owner!=canonical)return E_INVALIDARG;
        try{
            std::unique_ptr<NextGenCachedGasMask>candidate(new NextGenCachedGasMask);
            HRESULT hr=candidate->Geometry(d,geometry,0,752,2499);if(FAILED(hr))return hr;
            hr=candidate->Textures(d,geometry,native,true);if(FAILED(hr))return hr;
            hr=candidate->Part(d,c,0,geometry,native,2499);if(FAILED(hr))return hr;
            candidate->ready_=true;out=std::move(candidate);return S_OK;
        }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}
    }
    // Both accepted filter submeshes use the same opaque adapter/material.
    // Pack their unchanged streams once and retain their two draw ranges.
    static HRESULT LoadFilter(ID3D11Device1*d,ID3D11DeviceContext1*c,const wchar_t*geometry,
        const wchar_t*native,std::unique_ptr<NextGenCachedGasMask>&out){
        if(!d||!c||!geometry||!native||c->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return E_INVALIDARG;
        ComPtr<ID3D11Device>owner,canonical;c->GetDevice(owner.GetAddressOf());
        if(FAILED(d->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))||owner!=canonical)return E_INVALIDARG;
        try{
            std::unique_ptr<NextGenCachedGasMask>candidate(new NextGenCachedGasMask);
            std::vector<unsigned char>vertices,indices,bytes,material,palette;
            const wchar_t*names[]={L"rim",L"body"};const UINT counts[]={42,391},draws[]={120,1308};
            for(unsigned part=0;part<2;++part){
                wchar_t path[MAX_PATH];if(!CachedGasMask::Path(path,geometry,names[part]))return E_INVALIDARG;
                HRESULT hr=File(path,L"vertices.bin",bytes,counts[part]*32);if(FAILED(hr))return hr;
                for(UINT i=0;i<counts[part];++i){const auto*v=bytes.data()+i*32;unsigned sum=0;
                    for(unsigned j=0;j<4;++j){if(v[20+j])return E_INVALIDARG;sum+=v[24+j];}
                    if(sum!=255)return E_INVALIDARG;
                }
                vertices.insert(vertices.end(),bytes.begin(),bytes.end());
                hr=File(path,L"indices.bin",bytes,draws[part]*4);if(FAILED(hr))return hr;
                for(UINT i=0;i<draws[part];++i){UINT index;memcpy(&index,bytes.data()+i*4,4);
                    if(index>=counts[part])return E_INVALIDARG;index+=part?counts[0]:0;
                    memcpy(bytes.data()+i*4,&index,4);
                }
                indices.insert(indices.end(),bytes.begin(),bytes.end());
                hr=File(path,L"cb5.bin",bytes,64);if(FAILED(hr))return hr;
                if(part&&bytes!=material)return E_INVALIDARG;material=bytes;
                hr=File(path,L"cb8.bin",bytes,3856);if(FAILED(hr))return hr;
                if(part&&bytes!=palette)return E_INVALIDARG;palette=bytes;
            }
            HRESULT hr=Buffer(d,vertices.data(),UINT(vertices.size()),D3D11_BIND_VERTEX_BUFFER,true,candidate->vertices_[0]);if(FAILED(hr))return hr;
            hr=Buffer(d,indices.data(),UINT(indices.size()),D3D11_BIND_INDEX_BUFFER,true,candidate->indices_[0]);if(FAILED(hr))return hr;
            hr=candidate->Textures(d,geometry,native,true);if(FAILED(hr))return hr;
            hr=candidate->Part(d,c,0,geometry,native,1428);if(FAILED(hr))return hr;
            candidate->ready_=true;out=std::move(candidate);return S_OK;
        }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}
    }
    // The measured syringe uses this same native opaque VS/PS, camera,
    // material layout, samplers and identity bone palettes. Reuse that factory
    // without allocating mask glass resources or another rendering surface.
    static HRESULT LoadHealing(ID3D11Device1*d,ID3D11DeviceContext1*c,const wchar_t*geometry,
        const wchar_t*native,std::unique_ptr<NextGenCachedGasMask>&out){
        if(!d||!c||!geometry||!native||c->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return E_INVALIDARG;
        ComPtr<ID3D11Device>owner,canonical;c->GetDevice(owner.GetAddressOf());
        if(FAILED(d->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))||owner!=canonical)return E_INVALIDARG;
        try{
            std::unique_ptr<NextGenCachedGasMask>candidate(new NextGenCachedGasMask);
            HRESULT hr=candidate->Geometry(d,geometry,0,420,1248);if(FAILED(hr))return hr;
            hr=candidate->Textures(d,geometry,native,true);if(FAILED(hr))return hr;
            hr=candidate->Part(d,c,0,geometry,native,1248);if(FAILED(hr))return hr;
            candidate->ready_=true;out=std::move(candidate);return S_OK;
        }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}
    }
    static HRESULT Load(ID3D11Device1*d,ID3D11DeviceContext1*c,const wchar_t*geometry,
        const wchar_t*native,std::unique_ptr<NextGenCachedGasMask>&out){
        if(!d||!c||!geometry||!native||c->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return E_INVALIDARG;
        ComPtr<ID3D11Device>owner,canonical;c->GetDevice(owner.GetAddressOf());
        if(FAILED(d->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))||owner!=canonical)return E_INVALIDARG;
        try{
            std::unique_ptr<NextGenCachedGasMask>candidate(new NextGenCachedGasMask);
            for(unsigned i=0;i<2;++i){const HRESULT hr=candidate->Geometry(d,geometry,i);if(FAILED(hr))return hr;}
            HRESULT hr=candidate->Textures(d,geometry,native);if(FAILED(hr))return hr;
            for(unsigned i=0;i<3;++i){hr=candidate->Part(d,c,i,geometry,native);if(FAILED(hr))return hr;}
            candidate->ready_=true;out=std::move(candidate);return S_OK;
        }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}
    }
    Pass* ForReplay(unsigned part){return ready_&&part<3?&parts_[part]:nullptr;}
    ID3D11ShaderResourceView* Texture(unsigned part,unsigned slot,bool cracked=false)const{
        if(!ready_||part>2)return nullptr;
        if(!part)return slot<3?body_[slot].Get():nullptr;
        if(!slot)return glass_[cracked?1:0].Get();
        return part==1&&slot==2?glassDetail_.Get():nullptr;
    }
};
}
#endif

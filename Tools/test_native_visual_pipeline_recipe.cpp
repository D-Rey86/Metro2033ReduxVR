#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualPipelineRecipe.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualMaterialArchive.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <iterator>
#include <cstddef>
using namespace NativeVisualReplay;
// Lock the field decoder's development ABI to the actual SDK layout.
static_assert(sizeof(PipelineRecipe)==1252,"recipe decoder ABI");
static_assert(offsetof(PipelineRecipe,raster)==36&&offsetof(PipelineRecipe,blend)==76
    &&offsetof(PipelineRecipe,depth)==340&&offsetof(PipelineRecipe,blendFactor)==392
    &&offsetof(PipelineRecipe,sampleMask)==408&&offsetof(PipelineRecipe,stencilRef)==412
    &&offsetof(PipelineRecipe,samplers)==416&&offsetof(PipelineRecipe,samplerMask)==1248,"recipe decoder offsets");
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){std::fprintf(stderr,"recipe check %u failed\n",checks);std::exit(1);}}
static void hr(HRESULT value){check(SUCCEEDED(value));}
int main(int argc,char**argv){
    bool hardware=false;std::string recipes,materials;
    for(int i=1;i<argc;++i){
        if(!std::strcmp(argv[i],"--hardware"))hardware=true;
        else if(!std::strcmp(argv[i],"--recipes")&&i+1<argc)recipes=argv[++i];
        else if(!std::strcmp(argv[i],"--materials")&&i+1<argc)materials=argv[++i];
        else {std::fprintf(stderr,"Invalid argument\n");return 2;}
    }
    ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;D3D_FEATURE_LEVEL level;
    hr(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,
        nullptr,0,nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),&level,c.GetAddressOf()));
    PipelineRecipe recipe;
    check(CapturePipelineRecipe(c.Get(),0,12,2,&recipe));
    check(ValidPipelineRecipe(recipe));
    check(!recipe.rasterPresent&&!recipe.blendPresent&&!recipe.depthPresent&&!recipe.samplerPresent);
    D3D11_RASTERIZER_DESC rd={};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_FRONT;
    rd.DepthClipEnable=TRUE;rd.ScissorEnable=TRUE;rd.DepthBias=3;rd.SlopeScaledDepthBias=.5f;
    ComPtr<ID3D11RasterizerState>r;hr(d->CreateRasterizerState(&rd,r.GetAddressOf()));c->RSSetState(r.Get());
    D3D11_BLEND_DESC bd={};bd.IndependentBlendEnable=TRUE;
    for(auto&target:bd.RenderTarget){target.BlendEnable=TRUE;target.SrcBlend=D3D11_BLEND_SRC_ALPHA;
        target.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;target.BlendOp=D3D11_BLEND_OP_ADD;
        target.SrcBlendAlpha=D3D11_BLEND_ONE;target.DestBlendAlpha=D3D11_BLEND_ZERO;
        target.BlendOpAlpha=D3D11_BLEND_OP_ADD;target.RenderTargetWriteMask=7;}
    ComPtr<ID3D11BlendState>b;hr(d->CreateBlendState(&bd,b.GetAddressOf()));
    const float factor[]={.1f,.2f,.3f,.4f};c->OMSetBlendState(b.Get(),factor,0x54321);
    D3D11_DEPTH_STENCIL_DESC dd={};dd.DepthEnable=TRUE;dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;dd.StencilReadMask=0x5a;dd.StencilWriteMask=0xa5;
    dd.FrontFace.StencilFailOp=dd.FrontFace.StencilDepthFailOp=dd.FrontFace.StencilPassOp=D3D11_STENCIL_OP_KEEP;
    dd.FrontFace.StencilFunc=D3D11_COMPARISON_ALWAYS;dd.BackFace=dd.FrontFace;
    ComPtr<ID3D11DepthStencilState>ds;hr(d->CreateDepthStencilState(&dd,ds.GetAddressOf()));
    c->OMSetDepthStencilState(ds.Get(),31);
    D3D11_SAMPLER_DESC sd={};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.ComparisonFunc=D3D11_COMPARISON_ALWAYS;sd.MaxAnisotropy=1;sd.MaxLOD=8;
    ComPtr<ID3D11SamplerState>s;hr(d->CreateSamplerState(&sd,s.GetAddressOf()));
    auto*raw=s.Get();c->PSSetSamplers(5,1,&raw);
    check(CapturePipelineRecipe(c.Get(),3,99,(1u<<2)|(1u<<5),&recipe));
    check(recipe.rasterPresent&&recipe.blendPresent&&recipe.depthPresent);
    check(recipe.samplerPresent==(1u<<5)&&recipe.slot==3&&recipe.frame==99);
    // Compare GetDesc results, not constructor requests: D3D may canonicalize.
    r->GetDesc(&rd);b->GetDesc(&bd);ds->GetDesc(&dd);s->GetDesc(&sd);
    check(!std::memcmp(&rd,&recipe.raster,sizeof(rd)));
    check(!std::memcmp(&bd,&recipe.blend,sizeof(bd)));
    check(!std::memcmp(&dd,&recipe.depth,sizeof(dd)));
    check(!std::memcmp(&sd,&recipe.samplers[5],sizeof(sd)));
    check(!std::memcmp(factor,recipe.blendFactor,sizeof(factor)));
    check(recipe.sampleMask==0x54321&&recipe.stencilRef==31);
    // Capture is read-only: bound identities, factors and dynamic values retained.
    ComPtr<ID3D11BlendState>after;float afterFactor[4];UINT mask;
    c->OMGetBlendState(after.GetAddressOf(),afterFactor,&mask);
    check(after.Get()==b.Get()&&mask==0x54321&&!std::memcmp(factor,afterFactor,sizeof(factor)));
    PipelineRecipe previous=recipe;
    check(BasePipelineOnly(c.Get()));check(!BasePipelineOnly(nullptr));
    ComPtr<ID3D11Device1>d1;hr(d.As(&d1));
    D3D11_RASTERIZER_DESC1 extended={};
    extended.FillMode=D3D11_FILL_SOLID;extended.CullMode=D3D11_CULL_NONE;
    extended.DepthClipEnable=TRUE;extended.ForcedSampleCount=1;
    ComPtr<ID3D11RasterizerState1>extendedState;
    hr(d1->CreateRasterizerState1(&extended,extendedState.GetAddressOf()));c->RSSetState(extendedState.Get());
    check(!BasePipelineOnly(c.Get()));
    check(!CapturePipelineRecipe(c.Get(),3,99,(1u<<2)|(1u<<5),&recipe));
    check(!std::memcmp(&previous,&recipe,sizeof(recipe)));c->RSSetState(r.Get());
    D3D11_BLEND_DESC1 logic={};
    for(auto&t:logic.RenderTarget){t.SrcBlend=D3D11_BLEND_ONE;t.DestBlend=D3D11_BLEND_ZERO;
        t.BlendOp=D3D11_BLEND_OP_ADD;t.SrcBlendAlpha=D3D11_BLEND_ONE;t.DestBlendAlpha=D3D11_BLEND_ZERO;
        t.BlendOpAlpha=D3D11_BLEND_OP_ADD;t.LogicOp=D3D11_LOGIC_OP_COPY;t.RenderTargetWriteMask=15;}
    logic.RenderTarget[0].LogicOpEnable=TRUE;ComPtr<ID3D11BlendState1>logicState;
    hr(d1->CreateBlendState1(&logic,logicState.GetAddressOf()));
    c->OMSetBlendState(logicState.Get(),factor,0x54321);
    check(!BasePipelineOnly(c.Get()));
    check(!CapturePipelineRecipe(c.Get(),3,99,(1u<<2)|(1u<<5),&recipe));
    check(!std::memcmp(&previous,&recipe,sizeof(recipe)));c->OMSetBlendState(b.Get(),factor,0x54321);
    check(BasePipelineOnly(c.Get()));
    check(!CapturePipelineRecipe(nullptr,0,1,0,&recipe));
    check(!CapturePipelineRecipe(c.Get(),6,1,0,&recipe));
    check(!CapturePipelineRecipe(c.Get(),0,1,1u<<16,&recipe));
    check(!std::memcmp(&previous,&recipe,sizeof(recipe)));
    ComPtr<ID3D11DeviceContext>deferred;hr(d->CreateDeferredContext(0,deferred.GetAddressOf()));
    check(!CapturePipelineRecipe(deferred.Get(),0,1,0,&recipe));
    recipe.version=0;check(!ValidPipelineRecipe(recipe));recipe=previous;
    recipe.bytes=0;check(!ValidPipelineRecipe(recipe));recipe=previous;
    recipe.samplerPresent|=1;check(!ValidPipelineRecipe(recipe));recipe=previous;
    // One new temp file; cleanup only this exact test-owned path.
    wchar_t temp[MAX_PATH],path[MAX_PATH];check(GetTempPathW(MAX_PATH,temp)!=0);
    check(GetTempFileNameW(temp,L"cpr",0,path)!=0);check(DeleteFileW(path)!=FALSE);
    check(WritePipelineRecipe(path,recipe));check(!WritePipelineRecipe(path,recipe));
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(file!=INVALID_HANDLE_VALUE);PipelineRecipe loaded;DWORD count=0;
    check(ReadFile(file,&loaded,sizeof(loaded),&count,nullptr)&&count==sizeof(loaded));
    check(CloseHandle(file)!=FALSE);check(!std::memcmp(&recipe,&loaded,sizeof(recipe)));
    check(DeleteFileW(path)!=FALSE);
    // All mip bytes, view subranges, BC family and create-new protection.
    for(UINT format : {UINT(DXGI_FORMAT_BC1_UNORM),UINT(DXGI_FORMAT_BC3_UNORM_SRGB)}){
        D3D11_TEXTURE2D_DESC td={};td.Width=td.Height=8;td.MipLevels=4;td.ArraySize=1;
        td.Format=DXGI_FORMAT(format);td.SampleDesc.Count=1;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        td.Usage=D3D11_USAGE_IMMUTABLE;
        MaterialHeader mh;mh.width=mh.height=8;mh.mips=4;mh.format=mh.viewFormat=format;mh.firstMip=1;mh.viewMips=3;
        check(ValidMaterialHeader(mh));
        std::vector<unsigned char> data[4];D3D11_SUBRESOURCE_DATA initial[4]={};
        for(UINT mip=0;mip<4;++mip){
            data[mip].resize(MaterialRowBytes(mh,mip)*MaterialRows(mh,mip));
            for(size_t j=0;j<data[mip].size();++j)data[mip][j]=static_cast<unsigned char>(j+17*mip);
            initial[mip].pSysMem=data[mip].data();initial[mip].SysMemPitch=MaterialRowBytes(mh,mip);
        }
        ComPtr<ID3D11Texture2D>texture;hr(d->CreateTexture2D(&td,initial,texture.GetAddressOf()));
        D3D11_SHADER_RESOURCE_VIEW_DESC vd={};vd.Format=td.Format;vd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
        vd.Texture2D.MostDetailedMip=1;vd.Texture2D.MipLevels=3;
        ComPtr<ID3D11ShaderResourceView>view,loadedView;hr(d->CreateShaderResourceView(texture.Get(),&vd,view.GetAddressOf()));
        check(WriteMaterialArchive(c.Get(),view.Get(),path));check(!WriteMaterialArchive(c.Get(),view.Get(),path));
        check(ReadMaterialArchive(d.Get(),path,loadedView));
        D3D11_SHADER_RESOURCE_VIEW_DESC got={};loadedView->GetDesc(&got);check(!std::memcmp(&got,&vd,sizeof(vd)));
        check(DeleteFileW(path)!=FALSE);
        check(WriteMaterialArchive(c.Get(),loadedView.Get(),path));
        HANDLE materialFile=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        check(materialFile!=INVALID_HANDLE_VALUE);DWORD gotBytes=0;MaterialHeader actual;
        check(ReadFile(materialFile,&actual,sizeof(actual),&gotBytes,nullptr)&&gotBytes==sizeof(actual));
        check(!std::memcmp(&actual,&mh,sizeof(mh)));
        for(UINT mip=0;mip<4;++mip){
            std::vector<unsigned char> actualBytes(data[mip].size());
            check(ReadFile(materialFile,actualBytes.data(),DWORD(actualBytes.size()),&gotBytes,nullptr)&&gotBytes==actualBytes.size());
            check(actualBytes==data[mip]);
        }
        check(CloseHandle(materialFile)!=FALSE);check(DeleteFileW(path)!=FALSE);
        const auto retained=loadedView.Get();check(!ReadMaterialArchive(d.Get(),path,loadedView));check(loadedView.Get()==retained);
        mh.width=4097;check(!ValidMaterialHeader(mh));mh.width=8;
        mh.viewMips=4;check(!ValidMaterialHeader(mh));mh.viewMips=3;
        mh.format=DXGI_FORMAT_R8G8B8A8_UNORM;check(!ValidMaterialHeader(mh));
        check(!WriteMaterialArchive(nullptr,view.Get(),path));
        check(!WriteMaterialArchive(c.Get(),nullptr,path));
    }
    // Recreate the actual captured immutable states on a FRESH device. This
    // verifies descriptor portability to this device, not native rendered pixels.
    if(!recipes.empty()){
        UINT capturedFrame=0;
        for(UINT i=0;i<6;++i){
            std::ifstream input(recipes+"/native_charger_pipeline_"+std::to_string(i)+".bin",std::ios::binary);
            PipelineRecipe native;
            check(bool(input.read(reinterpret_cast<char*>(&native),sizeof(native))));
            check(input.peek()==std::char_traits<char>::eof());
            check(ValidPipelineRecipe(native)&&native.slot==i);
            if(!i)capturedFrame=native.frame;
            check(native.frame==capturedFrame);
            if(native.rasterPresent){
                ComPtr<ID3D11RasterizerState> object;D3D11_RASTERIZER_DESC desc={};
                hr(d->CreateRasterizerState(&native.raster,object.GetAddressOf()));object->GetDesc(&desc);
                check(!std::memcmp(&desc,&native.raster,sizeof(desc)));
            }
            if(native.blendPresent){
                ComPtr<ID3D11BlendState> object;D3D11_BLEND_DESC desc={};
                hr(d->CreateBlendState(&native.blend,object.GetAddressOf()));object->GetDesc(&desc);
                check(!std::memcmp(&desc,&native.blend,sizeof(desc)));
            }
            if(native.depthPresent){
                ComPtr<ID3D11DepthStencilState> object;D3D11_DEPTH_STENCIL_DESC desc={};
                hr(d->CreateDepthStencilState(&native.depth,object.GetAddressOf()));object->GetDesc(&desc);
                check(!std::memcmp(&desc,&native.depth,sizeof(desc)));
            }
            for(UINT j=0;j<16;++j)if(native.samplerPresent&(1u<<j)){
                ComPtr<ID3D11SamplerState> object;D3D11_SAMPLER_DESC desc={};
                hr(d->CreateSamplerState(&native.samplers[j],object.GetAddressOf()));object->GetDesc(&desc);
                check(!std::memcmp(&desc,&native.samplers[j],sizeof(desc)));
            }
            std::printf("native slot %u frame %u samplerMask %x stencilRef %u sampleMask %x verified\n",
                i,native.frame,native.samplerMask,native.stencilRef,native.sampleMask);
        }
    }
    if(!materials.empty())for(UINT part=0;part<6;++part)for(UINT binding=0;binding<(part==0?3u:1u);++binding){
        const std::string name=materials+"/native_charger_material_"+std::to_string(part)+"_"+std::to_string(binding)+".bin";
        const std::wstring wide(name.begin(),name.end());
        ComPtr<ID3D11ShaderResourceView> material;
        check(ReadMaterialArchive(d.Get(),wide.c_str(),material));
        check(WriteMaterialArchive(c.Get(),material.Get(),path));
        std::ifstream original(name,std::ios::binary),roundtrip(path,std::ios::binary);
        const std::vector<char> originalBytes((std::istreambuf_iterator<char>(original)),{});
        const std::vector<char> roundtripBytes((std::istreambuf_iterator<char>(roundtrip)),{});
        check(!originalBytes.empty()&&originalBytes==roundtripBytes);
        original.close();roundtrip.close();check(DeleteFileW(path)!=FALSE);
        MaterialHeader info;std::memcpy(&info,originalBytes.data(),sizeof(info));
        std::printf("material %u/%u %ux%u mips %u format %u view %u+%u exact GPU roundtrip\n",
            part,binding,info.width,info.height,info.mips,info.format,info.firstMip,info.viewMips);
    }
    std::printf("PASS %u pipeline/material archive checks (%s); no Metro runtime claim\n",checks,hardware?"hardware":"WARP");
}

#define METRO_NEXTGEN_EXPERIMENTAL 1
#include "../ThirdParty/3Dmigoto/ThirdPartyLibs/DirectXTK-lib/include/DDSTextureLoader.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NextGenGasMaskCachedAsset.h"
#include <cstdlib>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){printf("FAIL NextGen mask asset check %u\n",checks);std::exit(1);}}
static void HR(HRESULT value){if(FAILED(value))printf("HRESULT %08X\n",unsigned(value));Check(SUCCEEDED(value));}
int wmain(int argc,wchar_t**argv){
    if(argc!=5){printf("Usage: test hardware|warp geometry native-materials incomplete-native-materials\n");return 2;}
    const bool hardware=!wcscmp(argv[1],L"hardware");Check(hardware||!wcscmp(argv[1],L"warp"));
    ComPtr<ID3D11Device>base;ComPtr<ID3D11DeviceContext>original;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,
        0,nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),nullptr,original.GetAddressOf()));
    ComPtr<ID3D11Device1>d;ComPtr<ID3D11DeviceContext1>c;HR(base.As(&d));HR(original.As(&c));
    D3D11_BUFFER_DESC bd={};bd.ByteWidth=4096;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3D11Buffer>sentinel;HR(d->CreateBuffer(&bd,nullptr,sentinel.GetAddressOf()));
    ID3D11Buffer*b=sentinel.Get();UINT first=16,count=16;
    for(UINT i=0;i<14;++i){c->VSSetConstantBuffers1(i,1,&b,&first,&count);c->PSSetConstantBuffers1(i,1,&b,&first,&count);}
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
    c->OMSetDepthStencilState(nullptr,123);const float factor[]={.2f,.4f,.6f,.8f};
    c->OMSetBlendState(nullptr,factor,0xabcdef01);
    auto unchanged=[&](){
        for(UINT i=0;i<14;++i){ComPtr<ID3D11Buffer>v,p;UINT vf=0,vc=0,pf=0,pc=0;
            c->VSGetConstantBuffers1(i,1,v.GetAddressOf(),&vf,&vc);c->PSGetConstantBuffers1(i,1,p.GetAddressOf(),&pf,&pc);
            Check(v.Get()==b&&p.Get()==b&&vf==first&&pf==first&&vc==count&&pc==count);}
        D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);Check(topology==D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
        ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;c->VSGetShader(vs.GetAddressOf(),nullptr,nullptr);c->PSGetShader(ps.GetAddressOf(),nullptr,nullptr);Check(!vs&&!ps);
        ComPtr<ID3D11DepthStencilState>depth;UINT ref=0;c->OMGetDepthStencilState(depth.GetAddressOf(),&ref);Check(!depth&&ref==123);
        ComPtr<ID3D11BlendState>blend;UINT mask=0;float got[4];c->OMGetBlendState(blend.GetAddressOf(),got,&mask);Check(!blend&&mask==0xabcdef01&&!memcmp(got,factor,sizeof(got)));
        for(UINT i=0;i<16;++i){ComPtr<ID3D11ShaderResourceView>v;c->PSGetShaderResources(i,1,v.GetAddressOf());Check(!v);}
    };
    unchanged();std::unique_ptr<NextGenCachedGasMask>asset;
    HR(NextGenCachedGasMask::Load(d.Get(),c.Get(),argv[2],argv[3],asset));Check(bool(asset));unchanged();
    for(unsigned i=0;i<3;++i){auto*pass=asset->ForReplay(i);Check(pass&&pass->ReadyFor(c.Get(),i+1,i==0?4:i==1?2:1));
        Check(!pass->NativeGeometry(c.Get()));EyeBindings eyes[2];Check(!pass->CanReplayStereo(c.Get(),eyes));}
    Check(!asset->ForReplay(3));
    Check(asset->Texture(1,0,false)&&asset->Texture(1,0,true)&&asset->Texture(1,0,false)!=asset->Texture(1,0,true));
    Check(asset->Texture(1,0,false)==asset->Texture(2,0,false));Check(!asset->Texture(2,1));
    auto*detail=asset->Texture(1,2);Check(detail!=nullptr);
    D3D11_SHADER_RESOURCE_VIEW_DESC vd={};detail->GetDesc(&vd);Check(vd.Texture2D.MipLevels==10&&vd.Texture2D.MostDetailedMip==0);
    ComPtr<ID3D11Resource>resource;detail->GetResource(resource.GetAddressOf());ComPtr<ID3D11Texture2D>texture;HR(resource.As(&texture));
    D3D11_TEXTURE2D_DESC td={};texture->GetDesc(&td);Check(td.Width==512&&td.Height==512&&td.MipLevels==10&&td.Usage==D3D11_USAGE_IMMUTABLE);
    auto*prior=asset.get();Check(FAILED(NextGenCachedGasMask::Load(nullptr,c.Get(),argv[2],argv[3],asset)));Check(asset.get()==prior);unchanged();
    // Missing third-pass pipeline must not replace the last complete asset.
    Check(FAILED(NextGenCachedGasMask::Load(d.Get(),c.Get(),argv[2],argv[4],asset)));Check(asset.get()==prior);unchanged();
    ComPtr<ID3D11DeviceContext1>deferred;HR(d->CreateDeferredContext1(0,deferred.GetAddressOf()));
    Check(FAILED(NextGenCachedGasMask::Load(d.Get(),deferred.Get(),argv[2],argv[3],asset)));Check(asset.get()==prior);unchanged();
    asset.reset();unchanged();c->ClearState();c->Flush();
    printf("PASS %u NextGen mask acquisition, atomic failure, full mip and state checks (%s); no visual acceptance\n",checks,hardware?"hardware":"WARP");
}

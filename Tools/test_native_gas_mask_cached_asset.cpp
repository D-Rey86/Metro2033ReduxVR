#include "../ThirdParty/3Dmigoto/ThirdPartyLibs/DirectXTK-lib/include/DDSTextureLoader.h"
#include "../ThirdParty/3Dmigoto/DirectX11/NativeGasMaskCachedAsset.h"
#include <cstdlib>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){printf("FAIL cached asset check %u\n",checks);std::exit(1);}}
static void hr(HRESULT value){if(FAILED(value))printf("HRESULT %08X\n",unsigned(value));check(SUCCEEDED(value));}
int wmain(int argc,wchar_t**argv){
    if(argc!=7){printf("Usage: test hardware|warp geometry shaders recipes materials incomplete-recipes\n");return 2;}
    const bool hardware=wcscmp(argv[1],L"hardware")==0;
    check(hardware||wcscmp(argv[1],L"warp")==0);
    ComPtr<ID3D11Device>base;ComPtr<ID3D11DeviceContext>original;
    hr(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,
        0,nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),nullptr,original.GetAddressOf()));
    ComPtr<ID3D11Device1>d;ComPtr<ID3D11DeviceContext1>c;hr(base.As(&d));hr(original.As(&c));
    D3D11_BUFFER_DESC bd={};bd.ByteWidth=4096;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3D11Buffer>sentinel;hr(d->CreateBuffer(&bd,nullptr,sentinel.GetAddressOf()));
    ID3D11Buffer*b=sentinel.Get();UINT first=16,count=16;
    for(UINT i=0;i<14;++i){c->VSSetConstantBuffers1(i,1,&b,&first,&count);c->PSSetConstantBuffers1(i,1,&b,&first,&count);}
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
    c->OMSetDepthStencilState(nullptr,123);const float factor[]={.2f,.4f,.6f,.8f};
    c->OMSetBlendState(nullptr,factor,0xabcdef01);
    auto unchanged=[&](){
        for(UINT i=0;i<14;++i){
            ComPtr<ID3D11Buffer>v,p;UINT vf=0,vc=0,pf=0,pc=0;
            c->VSGetConstantBuffers1(i,1,v.GetAddressOf(),&vf,&vc);
            c->PSGetConstantBuffers1(i,1,p.GetAddressOf(),&pf,&pc);
            check(v.Get()==b&&p.Get()==b&&vf==first&&pf==first&&vc==count&&pc==count);
        }
        D3D11_PRIMITIVE_TOPOLOGY topology;c->IAGetPrimitiveTopology(&topology);
        check(topology==D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
        ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;
        c->VSGetShader(vs.GetAddressOf(),nullptr,nullptr);c->PSGetShader(ps.GetAddressOf(),nullptr,nullptr);
        check(!vs&&!ps);
        ComPtr<ID3D11DepthStencilState>depth;UINT ref=0;c->OMGetDepthStencilState(depth.GetAddressOf(),&ref);
        check(!depth&&ref==123);
        ComPtr<ID3D11BlendState>blend;UINT mask=0;float got[4];c->OMGetBlendState(blend.GetAddressOf(),got,&mask);
        check(!blend&&mask==0xabcdef01&&!memcmp(got,factor,sizeof(got)));
        for(UINT i=0;i<16;++i){ComPtr<ID3D11ShaderResourceView>v;c->PSGetShaderResources(i,1,v.GetAddressOf());check(!v);}
    };
    unchanged();std::unique_ptr<CachedGasMask>asset;
    hr(CachedGasMask::Load(d.Get(),c.Get(),argv[2],argv[3],argv[4],argv[5],asset));
    check(bool(asset));for(unsigned i=0;i<2;++i)check(asset->ForReplay(i)!=nullptr);
    check(!asset->ForReplay(2));unchanged();
    check(asset->Glass(false)&&asset->Glass(true));
    check(asset->Glass(false)!=asset->Glass(true));
    const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned i=0;i<2;++i){
        const auto*g=asset->ForReplay(i)->NativeGeometry(c.Get());check(g!=nullptr);
        g->Submit(c.Get(),identity,[&](UINT countIndices,UINT start,INT baseVertex){
            check(countIndices==(i==0?5706u:216u)&&start==0&&baseVertex==0);
        });
        unchanged();
    }
    auto*prior=asset.get();
    check(FAILED(CachedGasMask::Load(nullptr,c.Get(),argv[2],argv[3],argv[4],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    // The body may initialize before the missing lens pipeline fails.
    check(FAILED(CachedGasMask::Load(d.Get(),c.Get(),argv[2],argv[3],argv[6],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    ComPtr<ID3D11DeviceContext1>deferred;hr(d->CreateDeferredContext1(0,deferred.GetAddressOf()));
    check(FAILED(CachedGasMask::Load(d.Get(),deferred.Get(),argv[2],argv[3],argv[4],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    // Missing live scene inputs must not make a cold-created part drawable.
    for(unsigned i=0;i<2;++i){EyeBindings eyes[2];check(!asset->ForReplay(i)->CanReplayStereo(c.Get(),eyes));}
    asset.reset();unchanged();c->ClearState();c->Flush();
    printf("PASS %u mask asset checks (%s); no game/visual acceptance\n",checks,hardware?"hardware":"WARP");
}

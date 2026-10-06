#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerCachedAsset.h"
#include <cstdlib>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void check(bool ok){++checks;if(!ok){printf("FAIL cached asset check %u\n",checks);std::exit(1);}}
static void hr(HRESULT value){if(FAILED(value))printf("HRESULT %08X\n",unsigned(value));check(SUCCEEDED(value));}
int wmain(int argc,wchar_t**argv){
    if(argc!=8){printf("Usage: test hardware|warp geometry shaders recipes materials incomplete-recipes animation-fixtures\n");return 2;}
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
    unchanged();std::unique_ptr<CachedCharger>asset;
    hr(CachedCharger::Load(d.Get(),c.Get(),argv[2],argv[3],argv[4],argv[5],asset));
    check(bool(asset));for(unsigned i=0;i<6;++i)check(asset->ForReplay(i)!=nullptr);
    check(!asset->ForReplay(6));unchanged();
    const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned i=0;i<6;++i){
        const auto*g=asset->ForReplay(i)->NativeGeometry(c.Get());check(g!=nullptr);
        g->Submit(c.Get(),identity,[&](UINT countIndices,UINT start,INT baseVertex){
            check(countIndices==AcquisitionProbe::Spec(i).indexCount&&start==0&&baseVertex==0);
        });
        unchanged();
    }
    auto*prior=asset.get();
    check(FAILED(CachedCharger::Load(nullptr,c.Get(),argv[2],argv[3],argv[4],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    // First five passes can initialize before the absent sixth recipe fails.
    check(FAILED(CachedCharger::Load(d.Get(),c.Get(),argv[2],argv[3],argv[6],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    check(FAILED(CachedCharger::Load(d.Get(),c.Get(),argv[2],argv[3],argv[4],L"missing-test-materials",asset)));
    check(asset.get()==prior);unchanged();
    ComPtr<ID3D11DeviceContext1>deferred;hr(d->CreateDeferredContext1(0,deferred.GetAddressOf()));
    check(FAILED(CachedCharger::Load(d.Get(),deferred.Get(),argv[2],argv[3],argv[4],argv[5],asset)));
    check(asset.get()==prior);unchanged();
    // Missing live scene inputs must not make a cold-created part drawable.
    for(unsigned i=0;i<6;++i){EyeBindings eyes[2];check(!asset->ForReplay(i)->CanReplayStereo(c.Get(),eyes));}
    // Existing measured pump/needle samples, not another game capture. Exercise
    // the new private-upload connection and unchanged native binding state.
    FILE*poses=nullptr;check(_wfopen_s(&poses,argv[7],L"rb")==0&&poses);
    unsigned samples=0;check(fread(&samples,sizeof(samples),1,poses)==1&&samples>0&&samples<=320);
    for(unsigned n=0;n<samples;++n){
        float fixture[480];check(fread(fixture,sizeof(fixture),1,poses)==1);
        check(asset->UploadBodyAnimation(c.Get(),fixture+160,160,n,n));
        check(!asset->UploadBodyAnimation(c.Get(),fixture+160,160,n,n+1));
    }
    check(fgetc(poses)==EOF);fclose(poses);unchanged();
    float invalid[160]={};
    check(!asset->UploadBodyAnimation(c.Get(),invalid,160,0,0));
    check(!asset->UploadBodyAnimation(c.Get(),nullptr,160,0,0));
    check(!asset->UploadBodyAnimation(c.Get(),invalid,159,0,0));
    check(!asset->RestoreBodyRest(nullptr));check(!asset->RestoreBodyRest(deferred.Get()));
    check(asset->RestoreBodyRest(c.Get()));unchanged();
    asset.reset();unchanged();c->ClearState();c->Flush();
    printf("PASS %u cold charger checks (%s); no game/visual acceptance\n",checks,hardware?"hardware":"WARP");
}

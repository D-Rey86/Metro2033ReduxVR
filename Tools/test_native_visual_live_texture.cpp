#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualLiveTexture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace NativeVisualReplay;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::fprintf(stderr,"FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT hr){Check(SUCCEEDED(hr));}
static ComPtr<ID3D11ShaderResourceView> View(ID3D11Device* d,bool cube) {
    D3D11_TEXTURE2D_DESC t={};t.Width=t.Height=4;t.MipLevels=1;t.ArraySize=cube?6:1;
    t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.SampleDesc.Count=1;t.Usage=D3D11_USAGE_DEFAULT;
    t.BindFlags=D3D11_BIND_SHADER_RESOURCE;t.MiscFlags=cube?D3D11_RESOURCE_MISC_TEXTURECUBE:0;
    ComPtr<ID3D11Texture2D> texture;HR(d->CreateTexture2D(&t,nullptr,texture.GetAddressOf()));
    ComPtr<ID3D11ShaderResourceView> view;HR(d->CreateShaderResourceView(texture.Get(),nullptr,view.GetAddressOf()));
    return view;
}
int main(int argc,char** argv) {
    const bool hardware=argc>1&&!std::strcmp(argv[1],"--hardware");
    ComPtr<ID3D11Device> d,other;ComPtr<ID3D11DeviceContext> c,otherContext;
    D3D_FEATURE_LEVEL level;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,
        nullptr,0,nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),&level,c.GetAddressOf()));
    HR(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
        D3D11_SDK_VERSION,other.GetAddressOf(),&level,otherContext.GetAddressOf()));
    auto a=View(d.Get(),true),b=View(d.Get(),true),flat=View(d.Get(),false),foreign=View(other.Get(),true);
    const auto cube=D3D11_SRV_DIMENSION_TEXTURECUBE;
    LiveTexture source;
    Check(!source.ObserveQualified(a.Get()));
    Check(source.Begin(d.Get(),cube,10,2,100));
    Check(!source.Get(d.Get(),10,2,100));
    Check(source.ObserveQualified(a.Get()));
    Check(source.Get(d.Get(),10,2,100)==a.Get());
    Check(!source.Get(d.Get(),11,2,100));Check(!source.Get(d.Get(),10,1,100));
    Check(!source.Get(d.Get(),10,2,101));Check(!source.Get(other.Get(),10,2,100));
    Check(source.Begin(d.Get(),cube,10,2,100));Check(source.ObserveQualified(a.Get()));
    Check(!source.ObserveQualified(b.Get()));Check(!source.Get(d.Get(),10,2,100));
    Check(!source.Begin(d.Get(),cube,10,2,100));Check(!source.ObserveQualified(a.Get()));
    Check(source.Begin(d.Get(),cube,11,2,100));Check(!source.Get(d.Get(),11,2,100));
    Check(source.ObserveQualified(b.Get()));Check(source.Get(d.Get(),11,2,100)==b.Get());
    Check(!source.ObserveQualified(nullptr));Check(!source.ObserveQualified(b.Get()));
    Check(source.Begin(d.Get(),cube,12,2,100));Check(!source.ObserveQualified(flat.Get()));
    Check(source.Begin(d.Get(),cube,13,2,100));Check(!source.ObserveQualified(foreign.Get()));
    Check(source.Begin(d.Get(),cube,14,2,100));Check(source.ObserveQualified(a.Get()));
    Check(source.Begin(d.Get(),cube,15,2,100));Check(!source.Get(d.Get(),15,2,100));
    Check(source.ObserveQualified(a.Get()));
    // Retain a real COM lifetime, not a raw pointer susceptible to reuse.
    auto* retained=a.Get();a.Reset();Check(source.Get(d.Get(),15,2,100)==retained);
    D3D11_SHADER_RESOURCE_VIEW_DESC desc={};retained->GetDesc(&desc);Check(desc.ViewDimension==cube);
    Check(source.Begin(d.Get(),cube,15,2,101));Check(!source.Get(d.Get(),15,2,101));
    Check(source.ObserveQualified(b.Get()));source.Invalidate();Check(!source.Get(d.Get(),15,2,101));
    Check(!source.Begin(d.Get(),cube,15,2,101));
    Check(source.Begin(d.Get(),D3D11_SRV_DIMENSION_TEXTURE2D,16,2,101));
    Check(source.ObserveQualified(flat.Get()));Check(source.Get(d.Get(),16,2,101)==flat.Get());
    Check(!source.Begin(d.Get(),cube,17,0,101));Check(!source.ObserveQualified(b.Get()));
    Check(!source.Begin(d.Get(),cube,17,2,0));Check(!source.Begin(nullptr,cube,17,2,101));
    Check(!source.Begin(d.Get(),D3D11_SRV_DIMENSION_UNKNOWN,17,2,101));
    Check(source.Begin(other.Get(),cube,18,2,101));Check(source.ObserveQualified(foreign.Get()));
    Check(!source.Get(d.Get(),18,2,101));Check(source.Get(other.Get(),18,2,101)==foreign.Get());
    source.Reset();Check(!source.Get(other.Get(),18,2,101));Check(!source.ObserveQualified(foreign.Get()));
    // Observation must never change the native binding.
    auto* native=flat.Get();c->PSSetShaderResources(1,1,&native);
    Check(source.Begin(d.Get(),cube,19,2,101));Check(source.ObserveQualified(b.Get()));
    ComPtr<ID3D11ShaderResourceView> bound;c->PSGetShaderResources(1,1,bound.GetAddressOf());
    Check(bound.Get()==flat.Get());
    std::printf("PASS %u live-texture ownership checks (%s); no Metro runtime/visual claim\n",checks,hardware?"hardware":"WARP");
}

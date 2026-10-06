#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualAcquisition.h"
#include <d3dcompiler.h>
#include <cstdlib>
using namespace NativeVisualReplay;
static unsigned checks;
static void Check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
static void HR(HRESULT hr){if(FAILED(hr))std::printf("HRESULT %08X\n",unsigned(hr));Check(SUCCEEDED(hr));}
int main(int argc,char** argv){
    const bool hardware=argc>1 && !std::strcmp(argv[1],"--hardware");
    const wchar_t* root=L"Builds/native-charger-approved-runtime-20260926";
    ComPtr<ID3D11Device> base;ComPtr<ID3D11DeviceContext> original;
    HR(D3D11CreateDevice(nullptr,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,nullptr,
        0,nullptr,0,D3D11_SDK_VERSION,base.GetAddressOf(),nullptr,original.GetAddressOf()));
    ComPtr<ID3D11Device1>d;ComPtr<ID3D11DeviceContext1>c;HR(base.As(&d));HR(original.As(&c));
    const char* vertex="float4 main(float4 p:POSITION):SV_Position{return p;}";
    const char* pixel="float4 main():SV_Target{return 1;}";
    ComPtr<ID3DBlob>v,p;
    HR(D3DCompile(vertex,std::strlen(vertex),nullptr,nullptr,nullptr,"main","vs_5_0",0,0,v.GetAddressOf(),nullptr));
    HR(D3DCompile(pixel,std::strlen(pixel),nullptr,nullptr,nullptr,"main","ps_5_0",0,0,p.GetAddressOf(),nullptr));
    ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;
    HR(d->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,vs.GetAddressOf()));
    HR(d->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,ps.GetAddressOf()));
    D3D11_INPUT_ELEMENT_DESC element={"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0};
    ComPtr<ID3D11InputLayout>layout;
    HR(d->CreateInputLayout(&element,1,v->GetBufferPointer(),v->GetBufferSize(),layout.GetAddressOf()));
    c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);
    D3D11_BUFFER_DESC bd={};bd.ByteWidth=4096;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3D11Buffer>cb;HR(d->CreateBuffer(&bd,nullptr,cb.GetAddressOf()));
    ID3D11Buffer* b=cb.Get();for(UINT slot=0;slot<14;++slot){c->VSSetConstantBuffers(slot,1,&b);c->PSSetConstantBuffers(slot,1,&b);}
    D3D11_TEXTURE2D_DESC td={};td.Width=td.Height=td.MipLevels=td.ArraySize=td.SampleDesc.Count=1;
    td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D>texture;HR(d->CreateTexture2D(&td,nullptr,texture.GetAddressOf()));
    ComPtr<ID3D11ShaderResourceView>srv;HR(d->CreateShaderResourceView(texture.Get(),nullptr,srv.GetAddressOf()));
    ID3D11ShaderResourceView* inputs[]={srv.Get(),srv.Get(),srv.Get()};c->PSSetShaderResources(0,3,inputs);
    AcquisitionProbe probe;
    Check(probe.Capture(d.Get(),c.Get(),root,1,1)==E_PENDING);Check(!probe.Started());
    const UINT vm[]={290,2,2,34,2,2},pm[]={34,6,4,4108,6,0};
    for(unsigned slot:{0u,1u,4u,3u,2u,5u}){
        const auto spec=AcquisitionProbe::Spec(slot);Check(spec.vsConstants==vm[slot]);Check(spec.psConstants==pm[slot]);
        HR(probe.Capture(d.Get(),c.Get(),root,slot,10));
        Check(FAILED(probe.Capture(d.Get(),c.Get(),root,slot,10)));
        ComPtr<ID3D11VertexShader>rv;c->VSGetShader(rv.GetAddressOf(),nullptr,nullptr);Check(rv.Get()==vs.Get());
        ComPtr<ID3D11PixelShader>rp;c->PSGetShader(rp.GetAddressOf(),nullptr,nullptr);Check(rp.Get()==ps.Get());
        for(UINT i=0;i<14;++i){
            ComPtr<ID3D11Buffer>r;c->VSGetConstantBuffers(i,1,r.GetAddressOf());Check(r.Get()==b);
            r.Reset();c->PSGetConstantBuffers(i,1,r.GetAddressOf());Check(r.Get()==b);
        }
        for(UINT i=0;i<3;++i){ComPtr<ID3D11ShaderResourceView>r;c->PSGetShaderResources(i,1,r.GetAddressOf());Check(r.Get()==srv.Get());}
    }
    Check(probe.Ready()==63);Check(!probe.Done());probe.FinishFrame(10);Check(!probe.Done());
    probe.FinishFrame(11);Check(probe.Done());Check(probe.Frame()==10);
    Check(probe.Write(L"Builds/native-private-acquisition-20260926/test-acquisition.json"));
    Check(FAILED(probe.Capture(d.Get(),c.Get(),root,0,11)));
    AcquisitionProbe missing;Check(FAILED(missing.Capture(d.Get(),c.Get(),L"nonexistent-test-assets",0,10)));
    Check(missing.Ready()==0);missing.FinishFrame(11);Check(missing.Done());
    AcquisitionProbe partial;HR(partial.Capture(d.Get(),c.Get(),root,0,10));
    Check(FAILED(partial.Capture(d.Get(),c.Get(),root,1,11)));Check(partial.Ready()==1);
    partial.FinishFrame(11);Check(partial.Done());
    c->ClearState();c->Flush();
    std::printf("PASS: %u private acquisition checks (%s); no native visual rendering tested\n",checks,hardware?"hardware":"WARP");
}

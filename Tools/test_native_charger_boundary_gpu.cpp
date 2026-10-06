#include "../ThirdParty/3Dmigoto/DirectX11/NativeChargerBoundaryGPU.h"
#include <cstdlib>
using namespace NativeChargerBoundaryGPU;
using Microsoft::WRL::ComPtr;
static unsigned checks=0;
static void Check(bool ok){++checks;if(!ok){std::printf("FAIL %u\n",checks);std::exit(1);}}
int main(int argc,char**){
    Plan p;Check(p.Native(1,100)==-1);Check(p.Native(2,3099)==-1);
    Check(p.Native(3,3100)==0);Check(p.Native(3,3100)==-1);
    Check(p.Exit(true,3,3100)==1);Check(p.Exit(true,3,3100)==-1);
    p.Tick(true,false,4000);Check(p.Exit(false,4,4999)==-1);
    p.Tick(true,true,4999);Check(p.Exit(false,4,5100)==-1);
    p.Tick(true,false,5200);Check(p.Exit(false,5,6200)==2&&p.Done(6200));
    Plan cancelled;cancelled.Native(1,0);cancelled.Tick(true,false,2000);
    Check(cancelled.Native(4,3100)==-1);Check(cancelled.Native(5,6100)==0);
    Check(cancelled.Exit(true,6,6101)==-1);Check(cancelled.Done(100000));
    ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;D3D_FEATURE_LEVEL level;
    Check(SUCCEEDED(D3D11CreateDevice(nullptr,argc>1?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,
        nullptr,0,nullptr,0,D3D11_SDK_VERSION,d.GetAddressOf(),&level,c.GetAddressOf())));
    unsigned words[20];for(unsigned i=0;i<20;++i)words[i]=i+100;
    D3D11_BUFFER_DESC desc={};desc.ByteWidth=sizeof(words);desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    desc.Usage=D3D11_USAGE_DEFAULT;D3D11_SUBRESOURCE_DATA initial={};initial.pSysMem=words;
    ComPtr<ID3D11Buffer>b;Check(SUCCEEDED(d->CreateBuffer(&desc,&initial,b.GetAddressOf())));
    ID3D11Buffer*bound=b.Get();c->PSSetConstantBuffers(3,1,&bound);c->PSSetConstantBuffers(12,1,&bound);
    Sample s;s.Capture(c.Get());Check(s.taken);
    for(const auto&x:s.constants){Check(SUCCEEDED(x.hr));Check(!std::memcmp(x.gpu,words,sizeof(words)));}
    ComPtr<ID3D11Buffer>after;c->PSGetConstantBuffers(3,1,after.GetAddressOf());Check(after.Get()==b.Get());
    // Direct GPU update intentionally differs from a stale CPU record.
    words[16]=999;c->UpdateSubresource(b.Get(),0,nullptr,words,0,0);
    Sample updated;updated.Capture(c.Get());Check(updated.constants[0].gpu[16]==999);
    Check(s.constants[0].gpu[16]==116);
    Sample absent;c->ClearState();absent.Capture(c.Get());Check(FAILED(absent.constants[0].hr));
    Sample samples[3]={s,updated,absent};FILE*f=nullptr;Check(tmpfile_s(&f)==0&&f);
    Check(Write(f,samples));std::fclose(f);
    std::printf("PASS: %u boundary GPU/plan checks (%s)\n",checks,argc>1?"hardware":"WARP");
}

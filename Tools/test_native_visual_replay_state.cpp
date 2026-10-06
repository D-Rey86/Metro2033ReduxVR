#include "../ThirdParty/3Dmigoto/DirectX11/NativeVisualReplayState.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace NativeVisualReplay;
static unsigned checks;
static void Check(bool ok) {
    ++checks;
    if (!ok) { std::fprintf(stderr,"FAIL %u\n",checks); std::exit(1); }
}
static void HR(HRESULT hr) {
    if (FAILED(hr)) std::fprintf(stderr,"HRESULT 0x%08lX\n",(unsigned long)hr);
    Check(SUCCEEDED(hr));
}
static ComPtr<ID3D11Buffer> Buffer(ID3D11Device1* device, UINT bind, unsigned seed) {
    unsigned data[16]; for (unsigned i=0;i<16;++i) data[i]=seed+i;
    D3D11_BUFFER_DESC d={}; d.ByteWidth=sizeof(data); d.BindFlags=bind;
    d.Usage=D3D11_USAGE_DEFAULT;
    D3D11_SUBRESOURCE_DATA initial={}; initial.pSysMem=data;
    ComPtr<ID3D11Buffer> result;
    HR(device->CreateBuffer(&d,&initial,result.GetAddressOf()));
    return result;
}
static void Contents(ID3D11Device1* d, ID3D11DeviceContext1* c,
    ID3D11Buffer* b,unsigned seed) {
    D3D11_BUFFER_DESC desc={}; b->GetDesc(&desc);
    desc.BindFlags=0; desc.Usage=D3D11_USAGE_STAGING;
    desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Buffer> staging;
    HR(d->CreateBuffer(&desc,nullptr,staging.GetAddressOf()));
    c->CopyResource(staging.Get(),b);
    D3D11_MAPPED_SUBRESOURCE mapped={};
    HR(c->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped));
    for(unsigned i=0;i<16;++i) Check(((unsigned*)mapped.pData)[i]==seed+i);
    c->Unmap(staging.Get(),0);
}
static void Run(D3D_DRIVER_TYPE driver, UINT flags) {
    ComPtr<ID3D11Device> base; ComPtr<ID3D11DeviceContext> baseContext;
    D3D_FEATURE_LEVEL level;
    HR(D3D11CreateDevice(nullptr,driver,nullptr,flags,nullptr,0,
        D3D11_SDK_VERSION,base.GetAddressOf(),&level,baseContext.GetAddressOf()));
    ComPtr<ID3D11Device1> device; ComPtr<ID3D11DeviceContext1> context;
    HR(base.As(&device)); HR(baseContext.As(&context));
    auto gameCB=Buffer(device.Get(),D3D11_BIND_CONSTANT_BUFFER,100);
    auto gameVB=Buffer(device.Get(),D3D11_BIND_VERTEX_BUFFER,200);
    auto gameIB=Buffer(device.Get(),D3D11_BIND_INDEX_BUFFER,300);
    ID3D11Buffer* cb=gameCB.Get(); context->VSSetConstantBuffers(0,1,&cb);
    ID3D11Buffer* vb=gameVB.Get(); UINT stride=16,offset=16;
    context->IASetVertexBuffers(1,1,&vb,&stride,&offset);
    context->IASetIndexBuffer(gameIB.Get(),DXGI_FORMAT_R32_UINT,4);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    State passes[6]; ComPtr<ID3D11Buffer> frozen[6];
    for(unsigned p=0;p<6;++p) {
        HR(passes[p].Create(device.Get()));
        for(unsigned q=0;q<p;++q) Check(passes[p].Get()!=passes[q].Get());
        unsigned data[16]; for(unsigned i=0;i<16;++i)data[i]=1000+p*100+i;
        context->UpdateSubresource(gameCB.Get(),0,nullptr,data,0,0);
        HR(CloneInputBuffer(device.Get(),context.Get(),gameCB.Get(),frozen[p]));
        Check(frozen[p].Get()!=gameCB.Get());
        Scope capture(context.Get(),passes[p]); Check(capture.Active());
        ID3D11Buffer* own=frozen[p].Get(); context->VSSetConstantBuffers(0,1,&own);
    }
    unsigned changed[16]; for(unsigned i=0;i<16;++i)changed[i]=9000+i;
    context->UpdateSubresource(gameCB.Get(),0,nullptr,changed,0,0);
    // Replaying and modifying pass-local buffers must not affect any other
    // pass, the game's constant buffer, or the shared weapon instance bytes.
    for(unsigned p=0;p<6;++p) {
        {
            Scope replay(context.Get(),passes[p]); Check(replay.Active());
            ComPtr<ID3D11Buffer> current;
            context->VSGetConstantBuffers(0,1,current.GetAddressOf());
            Check(current.Get()==frozen[p].Get());
            Contents(device.Get(),context.Get(),current.Get(),1000+p*100);
            auto privateInstance=Buffer(device.Get(),D3D11_BIND_VERTEX_BUFFER,6000+p*100);
            ID3D11Buffer* own=privateInstance.Get(); UINT ownStride=64,zero=0;
            context->IASetVertexBuffers(1,1,&own,&ownStride,&zero);
            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
        }
        ComPtr<ID3D11Buffer> actualCB,actualVB,actualIB;
        context->VSGetConstantBuffers(0,1,actualCB.GetAddressOf());
        UINT s=0,o=0; context->IAGetVertexBuffers(1,1,actualVB.GetAddressOf(),&s,&o);
        DXGI_FORMAT format; UINT ibOffset;
        context->IAGetIndexBuffer(actualIB.GetAddressOf(),&format,&ibOffset);
        D3D11_PRIMITIVE_TOPOLOGY topology;
        context->IAGetPrimitiveTopology(&topology);
        Check(actualCB.Get()==gameCB.Get()); Check(actualVB.Get()==gameVB.Get());
        Check(s==stride && o==offset); Check(actualIB.Get()==gameIB.Get());
        Check(format==DXGI_FORMAT_R32_UINT && ibOffset==4);
        Check(topology==D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        Contents(device.Get(),context.Get(),gameCB.Get(),9000);
        Contents(device.Get(),context.Get(),gameVB.Get(),200);
        Contents(device.Get(),context.Get(),gameIB.Get(),300);
    }
    ComPtr<ID3D11DeviceContext1> deferred;
    const HRESULT deferredResult=device->CreateDeferredContext1(0,deferred.GetAddressOf());
    if (flags & D3D11_CREATE_DEVICE_SINGLETHREADED) {
        // D3D11 intentionally disallows deferred contexts on this device mode.
        Check(deferredResult==DXGI_ERROR_INVALID_CALL);
    } else {
        HR(deferredResult);
        Scope refused(deferred.Get(),passes[0]); Check(!refused.Active());
        ComPtr<ID3D11Buffer> unchanged=frozen[0];
        Check(FAILED(CloneInputBuffer(device.Get(),deferred.Get(),gameCB.Get(),unchanged)));
        Check(unchanged.Get()==frozen[0].Get());
    }
    context->ClearState(); context->Flush();
}
int main(int argc,char** argv) {
    const bool hardware=argc>1 && !std::strcmp(argv[1],"--hardware");
    Run(hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,0);
    Run(hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,D3D11_CREATE_DEVICE_SINGLETHREADED);
    std::printf("PASS: %u real D3D11 replay ownership checks (%s)\n",checks,hardware?"hardware":"WARP");
}

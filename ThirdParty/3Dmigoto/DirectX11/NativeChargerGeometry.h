#pragma once
#include "NativeVisualReplayState.h"
#include <cstddef>

namespace NativeVisualReplay {
// Approved body geometry only. Native animation, instance, shaders, materials,
// render targets and existing eye routing remain entirely owned by the caller.
class ChargerGeometry {
    ComPtr<ID3D11Buffer> vertices_,indices_;
    ComPtr<ID3D11DeviceContext1> context_;
public:
    bool Ready()const{return vertices_&&indices_&&context_;}
    bool Initialize(ID3D11Device1* device,ID3D11DeviceContext1* context,
        const void* vertices,std::size_t vertexBytes,const void* indices,std::size_t indexBytes){
        if(Ready()||!device||!context||!vertices||!indices||vertexBytes!=5193*32||indexBytes!=15147*4
            ||context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return false;
        ComPtr<ID3D11Device> owner,canonical;context->GetDevice(owner.GetAddressOf());
        if(FAILED(device->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))||owner.Get()!=canonical.Get())return false;
        const unsigned* ix=static_cast<const unsigned*>(indices);
        for(unsigned i=0;i<15147;++i)if(ix[i]>=5193)return false;
        D3D11_BUFFER_DESC d={};d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_VERTEX_BUFFER;d.ByteWidth=5193*32;
        D3D11_SUBRESOURCE_DATA initial={};initial.pSysMem=vertices;
        ComPtr<ID3D11Buffer> vb,ib;
        if(FAILED(device->CreateBuffer(&d,&initial,vb.GetAddressOf())))return false;
        d.BindFlags=D3D11_BIND_INDEX_BUFFER;d.ByteWidth=15147*4;initial.pSysMem=indices;
        if(FAILED(device->CreateBuffer(&d,&initial,ib.GetAddressOf())))return false;
        vertices_=vb;indices_=ib;context_=context;return true;
    }
    bool Draw(ID3D11DeviceContext1* context,UINT startInstance){
        if(!Ready()||context!=context_.Get())return false;
        ComPtr<ID3D11Buffer> originalVB,originalIB;
        UINT stride=0,offset=0,indexOffset=0;DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
        D3D11_PRIMITIVE_TOPOLOGY topology;
        context->IAGetPrimitiveTopology(&topology);
        if(topology!=D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST)return false;
        context->IAGetVertexBuffers(0,1,originalVB.GetAddressOf(),&stride,&offset);
        context->IAGetIndexBuffer(originalIB.GetAddressOf(),&format,&indexOffset);
        if(!originalVB||!originalIB||stride!=32)return false;
        ID3D11Buffer* vb=vertices_.Get();UINT replacementStride=32,zero=0;
        context->IASetVertexBuffers(0,1,&vb,&replacementStride,&zero);
        context->IASetIndexBuffer(indices_.Get(),DXGI_FORMAT_R32_UINT,0);
        context->DrawIndexedInstanced(15147,1,0,0,startInstance);
        vb=originalVB.Get();context->IASetVertexBuffers(0,1,&vb,&stride,&offset);
        context->IASetIndexBuffer(originalIB.Get(),format,indexOffset);
        return true;
    }
};
}

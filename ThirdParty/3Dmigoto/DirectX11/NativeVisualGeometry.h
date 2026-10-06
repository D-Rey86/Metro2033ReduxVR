#pragma once
#include "NativeVisualReplayState.h"
#include <array>

namespace NativeVisualReplay {
// Private geometry, used with an identified native draw's live material/camera.
// Prepared at acquisition, so no material validation or allocation is needed
// between the body's submission and the later detail submissions.
struct Geometry {
    ComPtr<ID3D11Buffer> vertices, indices, instance;
    std::array<ComPtr<ID3D11Buffer>,14> constants;
    UINT stride=0, offset=0, indexOffset=0, mask=0;
    DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
    UINT count=0, start=0; INT base=0;
    bool Ready() const {
        if(!vertices||!indices||!instance||!stride||!count)return false;
        for(unsigned i=0;i<14;++i)if((mask&(1u<<i))&&!constants[i])return false;
        return format==DXGI_FORMAT_R16_UINT||format==DXGI_FORMAT_R32_UINT;
    }
    template<class Draw> void Submit(ID3D11DeviceContext1*c,const float pose[16],Draw draw) const {
        // Caller preflights all six immutable geometries before committing the
        // frame. Save/restore only the bindings replaced here, including ranges.
        ID3D11Buffer* oldVB[2]={};UINT oldStride[2]={},oldOffset[2]={};
        c->IAGetVertexBuffers(0,2,oldVB,oldStride,oldOffset);
        ID3D11Buffer* oldIB=nullptr;DXGI_FORMAT oldFormat;UINT oldIndexOffset=0;
        c->IAGetIndexBuffer(&oldIB,&oldFormat,&oldIndexOffset);
        ID3D11Buffer* oldCB[14]={};UINT first[14]={},length[14]={};
        for(unsigned i=0;i<14;++i)if(mask&(1u<<i))
            c->VSGetConstantBuffers1(i,1,&oldCB[i],&first[i],&length[i]);
        c->UpdateSubresource(instance.Get(),0,nullptr,pose,0,0);
        ID3D11Buffer* buffers[2]={vertices.Get(),instance.Get()};
        UINT strides[2]={stride,64},offsets[2]={offset,0};
        c->IASetVertexBuffers(0,2,buffers,strides,offsets);
        c->IASetIndexBuffer(indices.Get(),format,indexOffset);
        for(unsigned i=0;i<14;++i)if(mask&(1u<<i)){
            auto*b=constants[i].Get();c->VSSetConstantBuffers(i,1,&b);
        }
        draw(count,start,base);
        for(unsigned i=0;i<14;++i)if(mask&(1u<<i)){
            c->VSSetConstantBuffers1(i,1,&oldCB[i],&first[i],&length[i]);
            if(oldCB[i])oldCB[i]->Release();
        }
        c->IASetIndexBuffer(oldIB,oldFormat,oldIndexOffset);
        if(oldIB)oldIB->Release();
        c->IASetVertexBuffers(0,2,oldVB,oldStride,oldOffset);
        for(auto*b:oldVB)if(b)b->Release();
    }
};
}

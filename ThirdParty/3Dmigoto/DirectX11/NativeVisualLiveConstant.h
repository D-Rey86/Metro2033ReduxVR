#pragma once
#include "NativeVisualReplayState.h"

namespace NativeVisualReplay {
// Read-only live constant source. Validate descriptors only when the object or
// device changes; caller stamps a proven current-phase binding every frame.
// This is a lifetime/shape/freshness contract, not an ambient/light classifier.
class LiveConstant {
    ComPtr<ID3D11Buffer> buffer_;
    ComPtr<ID3D11Device1> device_;
    UINT bytes_=0;
    unsigned frame_=0;
    unsigned long long generation_=0;
public:
    void Reset(){buffer_.Reset();device_.Reset();bytes_=0;generation_=0;}
    bool Set(ID3D11Device1* device,ID3D11Buffer* buffer,UINT first,UINT count,
             unsigned frame,unsigned long long generation){
        if(!device||!buffer||!generation||first){Reset();return false;}
        if(buffer_.Get()!=buffer||device_.Get()!=device){
            Reset();D3D11_BUFFER_DESC desc={};buffer->GetDesc(&desc);
            ComPtr<ID3D11Device> owner,canonical;buffer->GetDevice(owner.GetAddressOf());
            if(FAILED(device->QueryInterface(IID_PPV_ARGS(canonical.GetAddressOf())))
                ||owner.Get()!=canonical.Get()||desc.BindFlags!=D3D11_BIND_CONSTANT_BUFFER
                ||!desc.ByteWidth||desc.ByteWidth%16||desc.ByteWidth>65536||desc.MiscFlags)return false;
            buffer_=buffer;device_=device;bytes_=desc.ByteWidth;
        }
        if(count<bytes_/16){Reset();return false;}
        frame_=frame;generation_=generation;return true;
    }
    bool Matches(ID3D11Device1* device,UINT bytes,unsigned frame,unsigned long long generation)const{
        return buffer_&&device_.Get()==device&&bytes_==bytes&&generation&&generation_==generation&&frame_==frame;
    }
    ID3D11Buffer* Buffer()const{return buffer_.Get();}
};
}

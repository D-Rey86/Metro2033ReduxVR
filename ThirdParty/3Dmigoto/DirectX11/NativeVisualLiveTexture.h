#pragma once
#include "NativeVisualReplayState.h"

namespace NativeVisualReplay {
// One semantic source, one phase, one frame. The caller must prove the native
// shader actually consumes this slot BEFORE calling ObserveQualified. This class
// cannot establish content freshness or shader semantics from an SRV pointer.
// No copies, readbacks, context writes or heap allocations. Descriptor/device
// checks occur only when the accepted view identity changes.
class LiveTexture {
    ComPtr<ID3D11Device> device_;
    ComPtr<ID3D11ShaderResourceView> view_;
    D3D11_SRV_DIMENSION dimension_=D3D11_SRV_DIMENSION_UNKNOWN;
    unsigned frame_=0,phase_=0;
    unsigned long long generation_=0;
    bool seen_=false,invalid_=true;
public:
    LiveTexture()=default;
    LiveTexture(const LiveTexture&)=delete;
    LiveTexture& operator=(const LiveTexture&)=delete;
    void Reset() {
        view_.Reset();device_.Reset();dimension_=D3D11_SRV_DIMENSION_UNKNOWN;
        frame_=phase_=0;generation_=0;seen_=false;invalid_=true;
    }
    // Repeating Begin for the SAME stamp must not erase a conflict or evidence.
    // A phase transition uses a separate instance or a new stamp. Generation
    // changes on scene/view-registry/device invalidation, not merely resolution.
    bool Begin(ID3D11Device* device,D3D11_SRV_DIMENSION dimension,
        unsigned frame,unsigned phase,unsigned long long generation) {
        if(!device || !phase || !generation ||
            (dimension!=D3D11_SRV_DIMENSION_TEXTURE2D &&
             dimension!=D3D11_SRV_DIMENSION_TEXTURECUBE)) {Reset();return false;}
        if(device_.Get()==device && dimension_==dimension && generation_==generation
            && frame_==frame && phase_==phase)return !invalid_;
        if(device_.Get()!=device || dimension_!=dimension || generation_!=generation)
            view_.Reset();
        if(device_.Get()!=device)device_=device;
        dimension_=dimension;frame_=frame;phase_=phase;generation_=generation;
        seen_=false;invalid_=false;return true;
    }
    bool ObserveQualified(ID3D11ShaderResourceView* view) {
        if(invalid_)return false;
        if(!view || (seen_ && view_.Get()!=view)) {Invalidate();return false;}
        if(view_.Get()!=view) {
            ComPtr<ID3D11Device> owner;view->GetDevice(owner.GetAddressOf());
            D3D11_SHADER_RESOURCE_VIEW_DESC desc={};view->GetDesc(&desc);
            if(owner.Get()!=device_.Get() || desc.ViewDimension!=dimension_) {
                Invalidate();return false;
            }
            view_=view;
        }
        seen_=true;return true;
    }
    void Invalidate(){view_.Reset();seen_=false;invalid_=true;}
    ID3D11ShaderResourceView* Get(ID3D11Device* device,unsigned frame,unsigned phase,
        unsigned long long generation)const {
        return !invalid_ && seen_ && device_.Get()==device && frame_==frame
            && phase_==phase && generation_==generation ? view_.Get():nullptr;
    }
};
}

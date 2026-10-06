#pragma once
#include "NativeVisualPass.h"

namespace NativeVisualReplay {
enum class Stage : unsigned { None=0, Body=1, Transparent=2, Normal=3 };

// Supplied from measured native bindings and the existing stereo view registry.
// Never infer a phase from output COUNT alone, nor create extra eye surfaces.
struct RouteEye {
    ID3D11RenderTargetView* body[3]={};
    ID3D11RenderTargetView* transparent=nullptr;
    ID3D11RenderTargetView* normal=nullptr;
    ID3D11DepthStencilView* bodyDepth=nullptr;
    ID3D11DepthStencilView* detailDepth=nullptr;
    ID3D11ShaderResourceView* sampledDepth=nullptr;
};

class Routes {
    struct Surface {
        ComPtr<ID3D11Resource> resource;
        UINT width=0,height=0,mip=0,slice=0;
        DXGI_FORMAT format=DXGI_FORMAT_UNKNOWN;
        bool Same(const Surface& other)const {
            return resource.Get()==other.resource.Get() && mip==other.mip && slice==other.slice;
        }
        bool Extent(const Surface& other)const {return width==other.width && height==other.height;}
    };
    struct OwnedEye {
        ComPtr<ID3D11RenderTargetView> body[3],transparent,normal;
        ComPtr<ID3D11DepthStencilView> bodyDepth,detailDepth;
        ComPtr<ID3D11ShaderResourceView> sampledDepth;
    };
    OwnedEye eyes_[2];
    unsigned long long generation_=0;
    bool ready_=false;

    static bool Texture(ID3D11Device* device,ID3D11View* view,UINT mip,UINT slice,
        bool array,Surface& out) {
        if(!view)return false;
        ComPtr<ID3D11Device> owner;view->GetDevice(owner.GetAddressOf());
        if(owner.Get()!=device)return false;
        ComPtr<ID3D11Resource> resource;view->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> texture;if(FAILED(resource.As(&texture)))return false;
        D3D11_TEXTURE2D_DESC d={};texture->GetDesc(&d);
        if(d.SampleDesc.Count!=1 || mip>=d.MipLevels || slice>=d.ArraySize
            || (!array && d.ArraySize!=1) || (d.MiscFlags&D3D11_RESOURCE_MISC_TEXTURECUBE))return false;
        out.resource=resource;out.mip=mip;out.slice=slice;
        out.width=d.Width>>mip;out.height=d.Height>>mip;
        return out.width!=0&&out.height!=0;
    }
    static bool Render(ID3D11Device* d,ID3D11RenderTargetView* v,Surface& out) {
        if(!v)return false;D3D11_RENDER_TARGET_VIEW_DESC desc={};v->GetDesc(&desc);
        UINT mip=0,slice=0;bool array=false;
        if(desc.ViewDimension==D3D11_RTV_DIMENSION_TEXTURE2D)mip=desc.Texture2D.MipSlice;
        else if(desc.ViewDimension==D3D11_RTV_DIMENSION_TEXTURE2DARRAY) {
            if(desc.Texture2DArray.ArraySize!=1)return false;
            mip=desc.Texture2DArray.MipSlice;slice=desc.Texture2DArray.FirstArraySlice;array=true;
        }else return false;
        out.format=desc.Format;return Texture(d,v,mip,slice,array,out);
    }
    static bool Depth(ID3D11Device* d,ID3D11DepthStencilView* v,Surface& out,bool readOnly) {
        if(!v)return false;D3D11_DEPTH_STENCIL_VIEW_DESC desc={};v->GetDesc(&desc);
        if(readOnly && !(desc.Flags&D3D11_DSV_READ_ONLY_DEPTH))return false;
        UINT mip=0,slice=0;bool array=false;
        if(desc.ViewDimension==D3D11_DSV_DIMENSION_TEXTURE2D)mip=desc.Texture2D.MipSlice;
        else if(desc.ViewDimension==D3D11_DSV_DIMENSION_TEXTURE2DARRAY) {
            if(desc.Texture2DArray.ArraySize!=1)return false;
            mip=desc.Texture2DArray.MipSlice;slice=desc.Texture2DArray.FirstArraySlice;array=true;
        }else return false;
        out.format=desc.Format;return Texture(d,v,mip,slice,array,out);
    }
    static bool SampledDepth(ID3D11Device* d,ID3D11ShaderResourceView* v,Surface& out) {
        if(!v)return false;D3D11_SHADER_RESOURCE_VIEW_DESC desc={};v->GetDesc(&desc);
        UINT mip=0,slice=0;bool array=false;
        if(desc.ViewDimension==D3D11_SRV_DIMENSION_TEXTURE2D) {
            mip=desc.Texture2D.MostDetailedMip;if(desc.Texture2D.MipLevels!=1)return false;
        }else if(desc.ViewDimension==D3D11_SRV_DIMENSION_TEXTURE2DARRAY) {
            if(desc.Texture2DArray.ArraySize!=1 || desc.Texture2DArray.MipLevels!=1)return false;
            mip=desc.Texture2DArray.MostDetailedMip;slice=desc.Texture2DArray.FirstArraySlice;array=true;
        }else return false;
        out.format=desc.Format;return Texture(d,v,mip,slice,array,out);
    }
public:
    Routes()=default;
    Routes(const Routes&)=delete;
    Routes& operator=(const Routes&)=delete;
    void Reset(){for(auto& eye:eyes_)eye=OwnedEye{};generation_=0;ready_=false;}

    // Transactional publication: a failed replacement invalidates the previous
    // route. Generation must change on view-registry/device/swap-chain reset.
    // GetDesc/QI/AddRef occur here only, never in the per-draw matching path.
    bool Configure(ID3D11Device* device,unsigned long long generation,const RouteEye (&input)[2]) {
        Reset();if(!device || !generation)return false;
        Surface body[2][3],color[2],normal[2],depth[2],detailDepth[2],sample[2];
        const DXGI_FORMAT formats[]={DXGI_FORMAT_R16G16B16A16_FLOAT,
            DXGI_FORMAT_R8G8B8A8_SNORM,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB};
        for(unsigned e=0;e<2;++e){
            for(unsigned i=0;i<3;++i)
                if(!Render(device,input[e].body[i],body[e][i]) || body[e][i].format!=formats[i]
                    || !body[e][0].Extent(body[e][i]))return false;
            if(!Render(device,input[e].transparent,color[e]) || color[e].format!=formats[0]
                || !body[e][0].Extent(color[e]) || !Render(device,input[e].normal,normal[e])
                || !normal[e].Same(body[e][1]) || normal[e].format!=formats[1])return false;
            for(unsigned i=0;i<3;++i)if(color[e].Same(body[e][i]))return false;
            if(!Depth(device,input[e].bodyDepth,depth[e],false)
                || !Depth(device,input[e].detailDepth,detailDepth[e],true)
                || !SampledDepth(device,input[e].sampledDepth,sample[e])
                || !depth[e].Same(detailDepth[e]) || !depth[e].Same(sample[e])
                || !body[e][0].Extent(depth[e])
                || depth[e].format!=DXGI_FORMAT_D24_UNORM_S8_UINT
                || detailDepth[e].format!=depth[e].format
                || sample[e].format!=DXGI_FORMAT_R24_UNORM_X8_TYPELESS)return false;
        }
        // Distinct views are insufficient if both accidentally expose eye 0.
        for(unsigned i=0;i<3;++i)if(body[0][i].Same(body[1][i]))return false;
        for(unsigned e=0;e<2;++e)
            for(unsigned i=0;i<3;++i)
                if(color[e].Same(body[1-e][i]))return false;
        if(color[0].Same(color[1]) || depth[0].Same(depth[1])
            || !body[0][0].Extent(body[1][0]))return false;
        for(unsigned e=0;e<2;++e){
            for(unsigned i=0;i<3;++i)eyes_[e].body[i]=input[e].body[i];
            eyes_[e].transparent=input[e].transparent;eyes_[e].normal=input[e].normal;
            eyes_[e].bodyDepth=input[e].bodyDepth;eyes_[e].detailDepth=input[e].detailDepth;
            eyes_[e].sampledDepth=input[e].sampledDepth;
        }
        generation_=generation;ready_=true;return true;
    }

    Stage Match(unsigned long long generation,unsigned eye,UINT count,
        ID3D11RenderTargetView* const* outputs,ID3D11DepthStencilView* depth)const {
        if(!ready_ || generation!=generation_ || eye>1 || !outputs)return Stage::None;
        const auto& e=eyes_[eye];
        if(count==3 && depth==e.bodyDepth.Get()) {
            for(unsigned i=0;i<3;++i)if(outputs[i]!=e.body[i].Get())return Stage::None;
            return Stage::Body;
        }
        if(count==1 && depth==e.detailDepth.Get()) {
            if(outputs[0]==e.transparent.Get())return Stage::Transparent;
            if(outputs[0]==e.normal.Get())return Stage::Normal;
        }
        return Stage::None;
    }

    // Fill only routing fields after matching the currently interrupted phase.
    // Projection/viewport/scene constants still require their own live policy.
    bool BindMatched(unsigned long long generation,unsigned currentEye,UINT count,
        ID3D11RenderTargetView* const* outputs,ID3D11DepthStencilView* depth,
        EyeBindings (&result)[2])const {
        const Stage stage=Match(generation,currentEye,count,outputs,depth);
        if(stage==Stage::None)return false;
        for(unsigned e=0;e<2;++e){
            auto& r=result[e];r.phase=static_cast<unsigned>(stage);r.outputCount=stage==Stage::Body?3:1;
            for(auto& output:r.outputs)output=nullptr;
            if(stage==Stage::Body){for(unsigned i=0;i<3;++i)r.outputs[i]=eyes_[e].body[i].Get();r.depth=eyes_[e].bodyDepth.Get();}
            else {r.outputs[0]=stage==Stage::Normal?eyes_[e].normal.Get():eyes_[e].transparent.Get();r.depth=eyes_[e].detailDepth.Get();}
        }
        return true;
    }
    ID3D11ShaderResourceView* DepthInput(unsigned long long generation,unsigned eye)const {
        return ready_ && generation==generation_ && eye<2?eyes_[eye].sampledDepth.Get():nullptr;
    }
};
}

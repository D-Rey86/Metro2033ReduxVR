#pragma once
#include "NativeVisualRoutes.h"

namespace NativeVisualReplay {
// The measured Next-Gen passes retain the original three G-buffer roles,
// transparent color, normal and shared world depth. They additionally write
// RG16Float motion and A8 transparency. Reuse the established validation and
// stereo bindings; own references to existing extra views, never new surfaces.
struct NextGenRouteEye {
    RouteEye common;
    ID3D11RenderTargetView* motion=nullptr;
    ID3D11RenderTargetView* alpha=nullptr;
};
class NextGenRoutes {
    Routes common_;
    ComPtr<ID3D11RenderTargetView> motion_[2],alpha_[2];
    bool ready_=false;
    struct Surface {
        ComPtr<ID3D11Resource> resource;
        UINT width=0,height=0,mip=0,slice=0,array=0;
        bool Same(const Surface& b)const {
            return resource.Get()==b.resource.Get()&&mip==b.mip&&slice==b.slice;
        }
        bool EyeLayout(const Surface& b)const {
            return width==b.width&&height==b.height&&array==b.array&&slice==b.slice;
        }
    };
    static bool Read(ID3D11Device* device,ID3D11RenderTargetView* view,Surface& out,
        DXGI_FORMAT expected=DXGI_FORMAT_UNKNOWN) {
        if(!device||!view)return false;
        ComPtr<ID3D11Device> owner;view->GetDevice(owner.GetAddressOf());
        if(owner.Get()!=device)return false;
        D3D11_RENDER_TARGET_VIEW_DESC v={};view->GetDesc(&v);
        if(expected!=DXGI_FORMAT_UNKNOWN&&v.Format!=expected)return false;
        if(v.ViewDimension==D3D11_RTV_DIMENSION_TEXTURE2D)out.mip=v.Texture2D.MipSlice;
        else if(v.ViewDimension==D3D11_RTV_DIMENSION_TEXTURE2DARRAY){
            if(v.Texture2DArray.ArraySize!=1)return false;
            out.mip=v.Texture2DArray.MipSlice;out.slice=v.Texture2DArray.FirstArraySlice;
        }else return false;
        view->GetResource(out.resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> texture;if(FAILED(out.resource.As(&texture)))return false;
        D3D11_TEXTURE2D_DESC d={};texture->GetDesc(&d);
        if(d.SampleDesc.Count!=1||out.mip>=d.MipLevels||out.slice>=d.ArraySize
            ||(d.MiscFlags&D3D11_RESOURCE_MISC_TEXTURECUBE)
            ||(v.ViewDimension==D3D11_RTV_DIMENSION_TEXTURE2D&&d.ArraySize!=1))return false;
        out.width=d.Width>>out.mip;out.height=d.Height>>out.mip;out.array=d.ArraySize;
        return out.width&&out.height;
    }
public:
    void Reset(){common_.Reset();for(auto& p:motion_)p.Reset();for(auto& p:alpha_)p.Reset();ready_=false;}
    // Descriptor/COM work is acquisition-only. Matching below is pointer-only.
    bool Configure(ID3D11Device* device,unsigned long long generation,const NextGenRouteEye (&input)[2]) {
        Reset();if(!device||!generation)return false;
        RouteEye common[2]={input[0].common,input[1].common};
        Surface old[2][4],motion[2],alpha[2];
        for(unsigned e=0;e<2;++e){
            for(unsigned i=0;i<4;++i)
                if(!Read(device,i<3?common[e].body[i]:common[e].transparent,old[e][i]))return false;
            if(!Read(device,input[e].motion,motion[e],DXGI_FORMAT_R16G16_FLOAT)
                ||!Read(device,input[e].alpha,alpha[e],DXGI_FORMAT_A8_UNORM)
                ||!motion[e].EyeLayout(old[e][0])||!alpha[e].EyeLayout(old[e][0])
                ||motion[e].Same(alpha[e]))return false;
        }
        if(motion[0].Same(motion[1])||alpha[0].Same(alpha[1]))return false;
        for(unsigned e=0;e<2;++e)for(unsigned other=0;other<2;++other)
            for(unsigned i=0;i<4;++i)
                if(motion[e].Same(old[other][i])||alpha[e].Same(old[other][i]))return false;
        if(!common_.Configure(device,generation,common))return false;
        for(unsigned e=0;e<2;++e){motion_[e]=input[e].motion;alpha_[e]=input[e].alpha;}
        ready_=true;return true;
    }
    Stage Match(unsigned long long generation,unsigned eye,UINT count,
        ID3D11RenderTargetView* const* outputs,ID3D11DepthStencilView* depth)const {
        if(!ready_||eye>1||!outputs||(count!=1&&count!=2&&count!=4))return Stage::None;
        const UINT baseCount=count==4?3:1;
        const Stage stage=common_.Match(generation,eye,baseCount,outputs,depth);
        if(stage==Stage::Body)return count==4&&outputs[3]==motion_[eye].Get()?stage:Stage::None;
        if(stage==Stage::Transparent)return count==2&&outputs[1]==alpha_[eye].Get()?stage:Stage::None;
        return stage==Stage::Normal&&count==1?stage:Stage::None;
    }
    bool BindMatched(unsigned long long generation,unsigned currentEye,UINT count,
        ID3D11RenderTargetView* const* outputs,ID3D11DepthStencilView* depth,EyeBindings (&result)[2])const {
        const Stage stage=Match(generation,currentEye,count,outputs,depth);
        if(stage==Stage::None||!common_.BindMatched(generation,currentEye,count==4?3:1,outputs,depth,result))return false;
        for(unsigned e=0;e<2;++e){auto& eye=result[e];
            if(stage==Stage::Body){eye.outputs[3]=motion_[e].Get();eye.outputCount=4;}
            else if(stage==Stage::Transparent){eye.outputs[1]=alpha_[e].Get();eye.outputCount=2;}
        }
        return true;
    }
    ID3D11ShaderResourceView* DepthInput(unsigned long long generation,unsigned eye)const {
        return ready_?common_.DepthInput(generation,eye):nullptr;
    }
};
}

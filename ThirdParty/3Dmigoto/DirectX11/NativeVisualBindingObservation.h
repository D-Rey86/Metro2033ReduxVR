#pragma once
// TEMPORARY, observation-only. No draw/Set/Map/CopyResource calls, no buffer reads.
// Capture six exact shader/count passes and three bounded away-state snapshots.
#include <d3d11_1.h>
#include <cstdio>

namespace NativeVisualObservation {
class Recorder {
    unsigned seen_=0, away_=0, lastAwayFrame_=0;
    bool opened_=false, failed_=false;
    wchar_t path_[MAX_PATH]={};
    static void Resource(FILE* f,ID3D11View* view) {
        if(!view){std::fprintf(f,"null");return;}
        ID3D11Resource* resource=nullptr;view->GetResource(&resource);
        D3D11_RESOURCE_DIMENSION dimension=D3D11_RESOURCE_DIMENSION_UNKNOWN;
        resource->GetType(&dimension);
        std::fprintf(f,"{\"view\":\"%p\",\"resource\":\"%p\",\"dimension\":%u",view,resource,(unsigned)dimension);
        ID3D11Texture2D* texture=nullptr;
        if(SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(&texture)))) {
            D3D11_TEXTURE2D_DESC d={};texture->GetDesc(&d);
            std::fprintf(f,",\"width\":%u,\"height\":%u,\"mips\":%u,\"array\":%u,\"format\":%u,\"samples\":%u,\"bind\":%u,\"misc\":%u",
                d.Width,d.Height,d.MipLevels,d.ArraySize,(unsigned)d.Format,d.SampleDesc.Count,d.BindFlags,d.MiscFlags);
            texture->Release();
        }
        std::fprintf(f,"}");resource->Release();
    }
    bool Write(ID3D11DeviceContext1* context,int slot,unsigned frame) {
        FILE* f=nullptr;
        if(_wfopen_s(&f,path_,opened_?L"ab":L"wb") || !f){failed_=true;return false;}
        opened_=true;
        std::fprintf(f,"{\"pass\":%d,\"frame\":%u,\"outputs\":[",slot,frame);
        ID3D11RenderTargetView* outputs[8]={};ID3D11DepthStencilView* depth=nullptr;
        context->OMGetRenderTargets(8,outputs,&depth);
        for(unsigned i=0;i<8;++i){if(i)std::fprintf(f,",");Resource(f,outputs[i]);if(outputs[i])outputs[i]->Release();}
        std::fprintf(f,"],\"depth\":");Resource(f,depth);if(depth)depth->Release();
        std::fprintf(f,",\"pixel_textures\":[");
        ID3D11ShaderResourceView* views[4]={};context->PSGetShaderResources(0,4,views);
        for(unsigned i=0;i<4;++i){
            if(i)std::fprintf(f,",");std::fprintf(f,"{\"slot\":%u,\"resource\":",i);Resource(f,views[i]);
            if(views[i]){D3D11_SHADER_RESOURCE_VIEW_DESC d={};views[i]->GetDesc(&d);
                std::fprintf(f,",\"view_dimension\":%u,\"view_format\":%u",(unsigned)d.ViewDimension,(unsigned)d.Format);views[i]->Release();}
            std::fprintf(f,"}");
        }
        std::fprintf(f,"],\"pixel_constants\":[");
        for(unsigned i=0;i<14;++i){
            ID3D11Buffer* b=nullptr;UINT first=0,count=0;context->PSGetConstantBuffers1(i,1,&b,&first,&count);
            if(i)std::fprintf(f,",");std::fprintf(f,"{\"slot\":%u,\"buffer\":\"%p\",\"first\":%u,\"count\":%u",i,b,first,count);
            if(b){D3D11_BUFFER_DESC d={};b->GetDesc(&d);std::fprintf(f,",\"bytes\":%u",d.ByteWidth);b->Release();}
            std::fprintf(f,"}");
        }
        ID3D11BlendState* blend=nullptr;FLOAT factor[4];UINT sampleMask=0;
        context->OMGetBlendState(&blend,factor,&sampleMask);
        D3D11_BLEND_DESC bd={};if(blend){blend->GetDesc(&bd);blend->Release();}
        std::fprintf(f,"],\"blend0\":{\"enabled\":%u,\"src\":%u,\"dst\":%u,\"op\":%u,\"src_alpha\":%u,\"dst_alpha\":%u,\"alpha_op\":%u,\"write_mask\":%u},\"sample_mask\":%u}\n",
            (unsigned)bd.RenderTarget[0].BlendEnable,(unsigned)bd.RenderTarget[0].SrcBlend,
            (unsigned)bd.RenderTarget[0].DestBlend,(unsigned)bd.RenderTarget[0].BlendOp,
            (unsigned)bd.RenderTarget[0].SrcBlendAlpha,(unsigned)bd.RenderTarget[0].DestBlendAlpha,
            (unsigned)bd.RenderTarget[0].BlendOpAlpha,(unsigned)bd.RenderTarget[0].RenderTargetWriteMask,sampleMask);
        const bool ok=std::ferror(f)==0;std::fclose(f);failed_=!ok;return ok;
    }
public:
    void SetPath(const wchar_t* path){wcscpy_s(path_,path);}
    bool Done()const{return failed_ || away_==3;}
    bool Needs(int slot)const{return slot>=0 && slot<6 && !(seen_&(1u<<slot)) && !Done();}
    void Native(ID3D11DeviceContext1* c,int slot,unsigned frame){
        if(Needs(slot)&&Write(c,slot,frame))seen_|=1u<<slot;
    }
    void Away(ID3D11DeviceContext1* c,unsigned frame){
        if(Done()||seen_!=63||(away_&&frame-lastAwayFrame_<30))return;
        if(Write(c,-1,frame)){++away_;lastAwayFrame_=frame;}
    }
};
}

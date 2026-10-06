#pragma once
// Temporary opt-in evidence collection. Never writes to game resources or binds
// rendering state. Small bounded GPU readbacks can stall; not release code.
#include <d3d11_1.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstring>

namespace NativeVisualLightingObservation {
using Microsoft::WRL::ComPtr;
class Recorder {
    unsigned counts_[5]={};
    ULONGLONG last_[5]={},start_=0;
    bool failed_=false,opened_=false;
    wchar_t path_[MAX_PATH]={};
    ComPtr<ID3D11RenderTargetView> body_,transparent_;
    ComPtr<ID3D11DepthStencilView> bodyDepth_,transparentDepth_;
    static void Texture(FILE* f,ID3D11ShaderResourceView* view) {
        if(!view){std::fprintf(f,"null");return;}
        D3D11_SHADER_RESOURCE_VIEW_DESC v={};view->GetDesc(&v);
        ComPtr<ID3D11Resource> r;view->GetResource(r.GetAddressOf());
        ComPtr<ID3D11Texture2D> t;D3D11_TEXTURE2D_DESC d={};
        if(SUCCEEDED(r.As(&t)))t->GetDesc(&d);
        std::fprintf(f,"{\"view\":\"%p\",\"resource\":\"%p\",\"dimension\":%u,\"format\":%u,\"width\":%u,\"height\":%u,\"mips\":%u,\"array\":%u,\"bind\":%u,\"misc\":%u}",
            view,r.Get(),unsigned(v.ViewDimension),unsigned(v.Format),d.Width,d.Height,d.MipLevels,d.ArraySize,d.BindFlags,d.MiscFlags);
    }
    static void Constant(FILE* f,ID3D11DeviceContext1* c,ID3D11Device* d,UINT slot) {
        ComPtr<ID3D11Buffer>b;UINT first=0,count=0;
        c->PSGetConstantBuffers1(slot,1,b.GetAddressOf(),&first,&count);
        std::fprintf(f,"{\"slot\":%u,\"buffer\":\"%p\",\"first\":%u,\"count\":%u",slot,b.Get(),first,count);
        HRESULT hr=E_INVALIDARG;UINT words[1024]={},size=0;
        if(b){D3D11_BUFFER_DESC desc={};b->GetDesc(&desc);
            if(desc.ByteWidth && desc.ByteWidth<=sizeof(words) && desc.BindFlags==D3D11_BIND_CONSTANT_BUFFER && !desc.MiscFlags) {
                size=desc.ByteWidth;desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
                ComPtr<ID3D11Buffer>copy;hr=d->CreateBuffer(&desc,nullptr,copy.GetAddressOf());
                if(SUCCEEDED(hr)){c->CopyResource(copy.Get(),b.Get());D3D11_MAPPED_SUBRESOURCE mapped={};
                    hr=c->Map(copy.Get(),0,D3D11_MAP_READ,0,&mapped);
                    if(SUCCEEDED(hr)){std::memcpy(words,mapped.pData,size);c->Unmap(copy.Get(),0);}}
            }
        }
        std::fprintf(f,",\"hr\":%ld,\"bytes\":%u,\"words\":[",long(hr),size);
        if(SUCCEEDED(hr))for(UINT i=0;i<size/4;++i)std::fprintf(f,"%s%u",i?",":"",words[i]);
        std::fprintf(f,"]}");
    }
public:
    void SetPath(const wchar_t* path){wcscpy_s(path_,path);}
    bool Done(ULONGLONG now)const {
        if(failed_ || (start_ && now-start_>120000))return true;
        for(unsigned n:counts_)if(n<3)return false;
        return true;
    }
    unsigned Count(unsigned kind)const{return kind<5?counts_[kind]:0;}
    // kind: 0 native body, 1 native glow, 2 holstered body phase,
    // 3 holstered transparent phase, 4 holstered recognized hand draw.
    int Select(int nativeSlot,bool out,bool hands,UINT outputCount,
        ID3D11RenderTargetView* target,ID3D11DepthStencilView* depth,ULONGLONG now) {
        if(Done(now)||!target)return -1;
        if(out&&nativeSlot==0&&outputCount==3&&depth){body_=target;bodyDepth_=depth;if(!start_)start_=now;return 0;}
        if(out&&nativeSlot==3&&outputCount==1&&depth){transparent_=target;transparentDepth_=depth;return 1;}
        if(out||!start_)return -1;
        if(hands)return 4;
        if(outputCount==3&&target==body_.Get()&&depth==bodyDepth_.Get())return 2;
        // The fullscreen pass just before transparency shares this RTV but
        // has NULL depth. It was measured in the first observer run; it is
        // not a source of the charger's transparent-phase light constants.
        if(outputCount==1&&target==transparent_.Get()&&depth&&depth==transparentDepth_.Get())return 3;
        return -1;
    }
    bool Due(int kind,ULONGLONG now)const {
        return kind>=0&&kind<5&&!Done(now)&&counts_[kind]<3
            &&(!counts_[kind]||now-last_[kind]>=1500);
    }
    bool Record(ID3D11DeviceContext1* c,int kind,ULONGLONG now,unsigned frame,
        unsigned long long vs,unsigned long long ps,UINT indices,bool out) {
        if(!c||!Due(kind,now)||c->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return false;
        FILE*f=nullptr;if(_wfopen_s(&f,path_,opened_?L"ab":L"wb")||!f){failed_=true;return false;}
        opened_=true;ComPtr<ID3D11Device>d;c->GetDevice(d.GetAddressOf());
        std::fprintf(f,"{\"schema\":2,\"kind\":%d,\"sample\":%u,\"frame\":%u,\"ms\":%llu,\"charger_out\":%s,\"vs\":\"%016llX\",\"ps\":\"%016llX\",\"indices\":%u,\"rtv\":[",
            kind,counts_[kind],frame,now,out?"true":"false",vs,ps,indices);
        ID3D11RenderTargetView* outputs[8]={};ComPtr<ID3D11DepthStencilView> depth;
        c->OMGetRenderTargets(8,outputs,depth.GetAddressOf());
        for(unsigned i=0;i<8;++i){std::fprintf(f,"%s\"%p\"",i?",":"",outputs[i]);if(outputs[i])outputs[i]->Release();}
        std::fprintf(f,"],\"dsv\":\"%p\",\"textures\":[",depth.Get());
        for(UINT slot=0;slot<4;++slot){ComPtr<ID3D11ShaderResourceView>view;c->PSGetShaderResources(slot,1,view.GetAddressOf());
            if(slot)std::fprintf(f,",");Texture(f,view.Get());}
        std::fprintf(f,"],\"constants\":[");
        const UINT slots[]={2,3,12};for(unsigned i=0;i<3;++i){if(i)std::fprintf(f,",");Constant(f,c,d.Get(),slots[i]);}
        std::fprintf(f,"]}\n");const bool ok=std::ferror(f)==0;std::fclose(f);
        if(!ok){failed_=true;return false;}++counts_[kind];last_[kind]=now;return true;
    }
};
}

#pragma once
#include "NativeVisualPass.h"
#include <cstdio>
#include <vector>
#include <cstring>

namespace NativeVisualReplay {
// Acquisition-only integration. There is intentionally no Replay call here.
// All six passes must be observed in one frame; never assemble a mixed pose.
class AcquisitionProbe {
    Pass passes_[6];
    HRESULT results_[6]={E_PENDING,E_PENDING,E_PENDING,E_PENDING,E_PENDING,E_PENDING};
    unsigned seen_=0,ready_=0,frame_=0;
    bool started_=false,done_=false;
    static const wchar_t* Name(unsigned slot) {
        static const wchar_t* names[]={L"body",L"detail-99",L"detail-180-a",
            L"detail-84",L"detail-180-b",L"detail-180-c"};
        return names[slot];
    }
    static HRESULT Buffer(ID3D11Device1* device,const wchar_t* root,unsigned slot,
        const wchar_t* file,UINT flags,ComPtr<ID3D11Buffer>& result) {
        wchar_t path[MAX_PATH];
        if(swprintf_s(path,L"%s\\%s\\%s",root,Name(slot),file)<0)return E_INVALIDARG;
        FILE* input=nullptr;if(_wfopen_s(&input,path,L"rb")||!input)return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        if(std::fseek(input,0,SEEK_END)!=0){std::fclose(input);return E_FAIL;}
        const long length=std::ftell(input);
        if(length<=0 || length>1048576 || std::fseek(input,0,SEEK_SET)!=0){std::fclose(input);return E_INVALIDARG;}
        std::vector<unsigned char> bytes(static_cast<size_t>(length));
        const bool read=std::fread(bytes.data(),1,bytes.size(),input)==bytes.size();std::fclose(input);
        if(!read)return E_FAIL;
        if(flags==D3D11_BIND_VERTEX_BUFFER && bytes.size()%32)return E_INVALIDARG;
        if(flags==D3D11_BIND_INDEX_BUFFER && bytes.size()%4)return E_INVALIDARG;
        if(flags==D3D11_BIND_CONSTANT_BUFFER && (bytes.size()%16 || bytes.size()>65536))return E_INVALIDARG;
        D3D11_BUFFER_DESC desc={};desc.ByteWidth=static_cast<UINT>(bytes.size());
        desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=flags;
        D3D11_SUBRESOURCE_DATA initial={};initial.pSysMem=bytes.data();
        return device->CreateBuffer(&desc,&initial,result.GetAddressOf());
    }
public:
    static PassSpec Spec(unsigned slot) {
        PassSpec s;if(slot>=6)return s;
        const UINT indices[]={15147,99,180,84,180,180};
        s.indexCount=indices[slot];s.phase=slot==0?1:slot==5?3:2;s.outputCount=slot==0?3:1;
        s.vsConstants=1u<<1;s.liveVSConstants=1u<<1;
        if(slot==0 || slot==3)s.vsConstants|=1u<<5;
        if(slot==0)s.vsConstants|=1u<<8;
        if(slot==0){s.psConstants=(1u<<1)|(1u<<5);s.livePSConstants=1u<<1;
            s.materialTextures=7;s.liveTextures=1u<<3;s.samplers=(1u<<1)|(1u<<5);}
        if(slot==1 || slot==4){s.psConstants=(1u<<1)|(1u<<2);s.livePSConstants=s.psConstants;
            s.materialTextures=1;s.liveTextures=1u<<1;s.samplers=(1u<<2)|(1u<<5);}
        if(slot==2){s.psConstants=1u<<2;s.livePSConstants=s.psConstants;
            s.materialTextures=1;s.liveTextures=1u<<1;s.samplers=(1u<<2)|(1u<<6);}
        if(slot==3){s.psConstants=(1u<<2)|(1u<<3)|(1u<<12);s.livePSConstants=s.psConstants;
            s.materialTextures=1;s.liveTextures=(1u<<1)|(1u<<2);s.samplers=(1u<<2)|(1u<<6)|(1u<<7);}
        if(slot==5){s.materialTextures=1;s.samplers=1u<<1;}
        return s;
    }
    bool Started()const{return started_;}
    bool Done()const{return done_;}
    unsigned Ready()const{return ready_;}
    unsigned Frame()const{return frame_;}
    // Access only a complete, immutable acquisition; coordinator owns no passes.
    Pass* ForReplay(unsigned slot){return done_&&ready_==63&&slot<6?&passes_[slot]:nullptr;}
    void FinishFrame(unsigned frame){if(started_ && frame!=frame_)done_=true;}
    HRESULT Capture(ID3D11Device1* device,ID3D11DeviceContext1* context,const wchar_t* root,
        unsigned slot,unsigned frame) {
        if(!device || !context || !root || slot>=6 || done_)return E_INVALIDARG;
        if(!started_){if(slot!=0)return E_PENDING;started_=true;frame_=frame;}
        if(frame!=frame_ || (seen_&(1u<<slot)))return E_INVALIDARG;
        seen_|=1u<<slot;
        ComPtr<ID3D11Buffer> vb,ib,cb5,cb8;
        HRESULT hr=Buffer(device,root,slot,L"vertices.bin",D3D11_BIND_VERTEX_BUFFER,vb);
        if(SUCCEEDED(hr))hr=Buffer(device,root,slot,L"indices.bin",D3D11_BIND_INDEX_BUFFER,ib);
        if(SUCCEEDED(hr) && (slot==0 || slot==3))hr=Buffer(device,root,slot,L"cb5.bin",D3D11_BIND_CONSTANT_BUFFER,cb5);
        if(SUCCEEDED(hr) && slot==0)hr=Buffer(device,root,slot,L"cb8.bin",D3D11_BIND_CONSTANT_BUFFER,cb8);
        if(SUCCEEDED(hr)){
            CaptureOverrides asset;asset.vertices=vb.Get();asset.indices=ib.Get();
            asset.stride=32;asset.indexFormat=DXGI_FORMAT_R32_UINT;
            asset.vsConstants[5]=cb5.Get();asset.vsConstants[8]=cb8.Get();
            hr=passes_[slot].Capture(device,context,Spec(slot),&asset);
        }
        results_[slot]=hr;if(SUCCEEDED(hr))ready_|=1u<<slot;
        return hr;
    }
    bool Write(const wchar_t* path)const {
        if(!done_)return false;
        FILE* f=nullptr;if(_wfopen_s(&f,path,L"wb")||!f)return false;
        std::fprintf(f,"{\"schema\":1,\"acquisition_only\":true,\"frame\":%u,\"seen_mask\":%u,\"ready_mask\":%u,\"results\":[",frame_,seen_,ready_);
        for(unsigned i=0;i<6;++i)std::fprintf(f,"%s\"%08X\"",i?",":"",static_cast<unsigned>(results_[i]));
        std::fprintf(f,"]}\n");bool ok=std::ferror(f)==0;return std::fclose(f)==0 && ok;
    }
};
}

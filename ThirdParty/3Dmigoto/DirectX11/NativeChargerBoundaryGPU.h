#pragma once
// Temporary, bounded GPU validation. Six small readbacks total may hitch.
// No render/input mutations. Do not retain this observer in release integration.
#include <d3d11_1.h>
#include <wrl/client.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace NativeChargerBoundaryGPU {
class Plan {
    bool started_=false,reference_=false,outEnd_=false,awayEnd_=false,away_=false;
    uint64_t start_=0,awayAt_=0;
    unsigned referenceFrame_=0;
public:
    void Tick(bool known,bool out,uint64_t now){
        if(!known||out){away_=false;return;}
        if(outEnd_&&!away_){away_=true;awayAt_=now;}
        if(!reference_){started_=false;}
    }
    int Native(unsigned frame,uint64_t now){
        if(reference_)return -1;
        if(!started_){started_=true;start_=now;}
        if(now-start_<3000)return -1;
        reference_=true;referenceFrame_=frame;return 0;
    }
    int Exit(bool out,unsigned frame,uint64_t now){
        if(out&&reference_&&!outEnd_&&frame==referenceFrame_){outEnd_=true;return 1;}
        if(!out&&outEnd_&&!awayEnd_&&away_&&now-awayAt_>=1000){awayEnd_=true;return 2;}
        return -1;
    }
    bool Done(uint64_t now)const{return awayEnd_||(started_&&now-start_>90000);}
};
struct Constant {
    uint64_t gpuBuffer=0,cpuBuffer=0;
    unsigned cpuFrame=0,bytes=0,firstConstant=0,numConstants=0;
    bool cpuValid=false;
    HRESULT hr=E_PENDING;
    unsigned cpu[20]={},gpu[20]={};
};
struct Sample {
    bool taken=false;
    unsigned frame=0;
    uint64_t rtv[8]={},depth=0,textures[4]={};
    Constant constants[2];
    void Capture(ID3D11DeviceContext* context){
        using Microsoft::WRL::ComPtr;
        if(!context||context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return;
        taken=true;
        ComPtr<ID3D11Device> device;context->GetDevice(device.GetAddressOf());
        ComPtr<ID3D11DeviceContext1> context1;
        if(FAILED(context->QueryInterface(IID_PPV_ARGS(context1.GetAddressOf()))))return;
        ID3D11RenderTargetView* views[8]={};ComPtr<ID3D11DepthStencilView>dsv;
        context->OMGetRenderTargets(8,views,dsv.GetAddressOf());
        depth=reinterpret_cast<uintptr_t>(dsv.Get());
        for(unsigned i=0;i<8;++i){rtv[i]=reinterpret_cast<uintptr_t>(views[i]);if(views[i])views[i]->Release();}
        ID3D11ShaderResourceView* srv[4]={};context->PSGetShaderResources(0,4,srv);
        for(unsigned i=0;i<4;++i){textures[i]=reinterpret_cast<uintptr_t>(srv[i]);if(srv[i])srv[i]->Release();}
        const unsigned slots[2]={3,12};
        for(unsigned i=0;i<2;++i){
            auto& result=constants[i];ComPtr<ID3D11Buffer>buffer;
            context1->PSGetConstantBuffers1(slots[i],1,buffer.GetAddressOf(),
                &result.firstConstant,&result.numConstants);
            result.gpuBuffer=reinterpret_cast<uintptr_t>(buffer.Get());
            result.hr=E_INVALIDARG;if(!buffer)continue;
            D3D11_BUFFER_DESC desc={};buffer->GetDesc(&desc);result.bytes=desc.ByteWidth;
            if(desc.ByteWidth<80||desc.ByteWidth>4096||result.firstConstant!=0||result.numConstants<5)continue;
            desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            desc.MiscFlags=0;desc.StructureByteStride=0;ComPtr<ID3D11Buffer> staging;
            result.hr=device->CreateBuffer(&desc,nullptr,staging.GetAddressOf());
            if(FAILED(result.hr))continue;
            context->CopyResource(staging.Get(),buffer.Get());D3D11_MAPPED_SUBRESOURCE mapped={};
            result.hr=context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped);
            if(SUCCEEDED(result.hr)){std::memcpy(result.gpu,mapped.pData,sizeof(result.gpu));context->Unmap(staging.Get(),0);}
        }
    }
};
inline bool Write(FILE*f,const Sample (&samples)[3]){
    if(!f)return false;
    std::fprintf(f,"{\"schema\":1,\"purpose\":\"native_glow_and_transparent_exit_gpu_validation\",\"samples\":[");
    for(unsigned k=0;k<3;++k){const auto&s=samples[k];
        std::fprintf(f,"%s{\"kind\":%u,\"taken\":%s,\"frame\":%u,\"depth\":\"%016llX\",\"rtv\":[",k?",":"",k,s.taken?"true":"false",s.frame,(unsigned long long)s.depth);
        for(unsigned i=0;i<8;++i)std::fprintf(f,"%s\"%016llX\"",i?",":"",(unsigned long long)s.rtv[i]);
        std::fprintf(f,"],\"textures\":[");for(unsigned i=0;i<4;++i)std::fprintf(f,"%s\"%016llX\"",i?",":"",(unsigned long long)s.textures[i]);
        std::fprintf(f,"],\"constants\":[");
        for(unsigned i=0;i<2;++i){const auto&c=s.constants[i];
            std::fprintf(f,"%s{\"slot\":%u,\"hr\":%ld,\"gpu_buffer\":\"%016llX\",\"cpu_buffer\":\"%016llX\",\"bytes\":%u,\"first_constant\":%u,\"num_constants\":%u,\"cpu_frame\":%u,\"cpu_valid\":%s,\"cpu\":[",i?",":"",i?12:3,long(c.hr),(unsigned long long)c.gpuBuffer,(unsigned long long)c.cpuBuffer,c.bytes,c.firstConstant,c.numConstants,c.cpuFrame,c.cpuValid?"true":"false");
            for(unsigned w=0;w<20;++w)std::fprintf(f,"%s%u",w?",":"",c.cpu[w]);
            std::fprintf(f,"],\"gpu\":[");for(unsigned w=0;w<20;++w)std::fprintf(f,"%s%u",w?",":"",c.gpu[w]);
            std::fprintf(f,"]}");
        }
        std::fprintf(f,"]}");
    }
    std::fprintf(f,"]}\n");return std::ferror(f)==0;
}
}

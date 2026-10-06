#pragma once
#include "NativeVisualReplayState.h"
#include <algorithm>
#include <vector>
#include <cstring>

namespace NativeVisualReplay {
// Cold development export, never called by release rendering. All mip levels
// and the exact SRV range survive; no guessed texture downscale or lighting bake.
struct MaterialHeader {
    UINT magic=0x31414d43,version=1,bytes=sizeof(UINT)*10;
    UINT width=0,height=0,mips=0,format=0,viewFormat=0,firstMip=0,viewMips=0;
};
inline UINT MaterialBlockBytes(UINT format){
    if(format>=DXGI_FORMAT_BC1_TYPELESS&&format<=DXGI_FORMAT_BC1_UNORM_SRGB)return 8;
    if(format>=DXGI_FORMAT_BC2_TYPELESS&&format<=DXGI_FORMAT_BC3_UNORM_SRGB)return 16;
    return 0;
}
inline bool ValidMaterialHeader(const MaterialHeader& h){
    UINT levels=1;for(UINT size=(std::max)(h.width,h.height);size>1;size>>=1)++levels;
    const UINT block=MaterialBlockBytes(h.format);
    // Typeless storage is allowed; typed views must belong to its same BC family.
    const UINT family=h.format>=70?(h.format-70)/3:~0u;
    return h.magic==0x31414d43&&h.version==1&&h.bytes==sizeof(h)
        &&h.width&&h.height&&h.width<=4096&&h.height<=4096
        &&block&&MaterialBlockBytes(h.viewFormat)==block
        &&h.viewFormat>=70&&(h.viewFormat-70)/3==family
        &&(h.viewFormat-70)%3!=0
        &&h.mips&&h.mips<=levels&&h.firstMip<h.mips
        &&h.viewMips&&h.viewMips<=h.mips-h.firstMip;
}
inline UINT MaterialRowBytes(const MaterialHeader& h,UINT mip){
    return ((std::max)(1u,h.width>>mip)+3)/4*MaterialBlockBytes(h.format);
}
inline UINT MaterialRows(const MaterialHeader& h,UINT mip){return ((std::max)(1u,h.height>>mip)+3)/4;}
inline bool WriteMaterialArchive(ID3D11DeviceContext* context,ID3D11ShaderResourceView* view,const wchar_t* path){
    if(!context||!view||!path||context->GetType()!=D3D11_DEVICE_CONTEXT_IMMEDIATE)return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC vd={};view->GetDesc(&vd);
    if(vd.ViewDimension!=D3D11_SRV_DIMENSION_TEXTURE2D)return false;
    ComPtr<ID3D11Resource> resource;view->GetResource(resource.GetAddressOf());
    ComPtr<ID3D11Texture2D> texture;if(FAILED(resource.As(&texture)))return false;
    D3D11_TEXTURE2D_DESC td={};texture->GetDesc(&td);
    if(td.ArraySize!=1||td.SampleDesc.Count!=1||td.MiscFlags||td.BindFlags!=D3D11_BIND_SHADER_RESOURCE)return false;
    ComPtr<ID3D11Device> device,owner;context->GetDevice(device.GetAddressOf());texture->GetDevice(owner.GetAddressOf());
    if(device.Get()!=owner.Get())return false;
    MaterialHeader h;h.width=td.Width;h.height=td.Height;h.mips=td.MipLevels;
    h.format=td.Format;h.viewFormat=vd.Format;h.firstMip=vd.Texture2D.MostDetailedMip;
    h.viewMips=vd.Texture2D.MipLevels==UINT(-1)?h.mips-h.firstMip:vd.Texture2D.MipLevels;
    if(!ValidMaterialHeader(h))return false;
    td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;if(FAILED(device->CreateTexture2D(&td,nullptr,staging.GetAddressOf())))return false;
    context->CopyResource(staging.Get(),texture.Get());
    HANDLE file=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    auto write=[&](const void*data,UINT count){DWORD written=0;return WriteFile(file,data,count,&written,nullptr)&&written==count;};
    bool ok=write(&h,sizeof(h));
    for(UINT mip=0;ok&&mip<h.mips;++mip){
        D3D11_MAPPED_SUBRESOURCE mapped={};
        if(FAILED(context->Map(staging.Get(),mip,D3D11_MAP_READ,0,&mapped))){ok=false;break;}
        const UINT row=MaterialRowBytes(h,mip),rows=MaterialRows(h,mip);
        ok=mapped.pData&&mapped.RowPitch>=row;
        for(UINT y=0;ok&&y<rows;++y)ok=write(static_cast<const unsigned char*>(mapped.pData)+size_t(y)*mapped.RowPitch,row);
        context->Unmap(staging.Get(),mip);
    }
    const bool closed=CloseHandle(file)!=FALSE;return ok&&closed;
}
// Offline/cold reconstruction for validation. Never accepts targets/cubes or
// opaque pointer metadata. All input lengths bounded before allocation.
inline bool ReadMaterialArchive(ID3D11Device* device,const wchar_t* path,ComPtr<ID3D11ShaderResourceView>& out){
    if(!device||!path)return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    auto read=[&](void*data,UINT count){DWORD got=0;return ReadFile(file,data,count,&got,nullptr)&&got==count;};
    MaterialHeader h;bool ok=read(&h,sizeof(h))&&ValidMaterialHeader(h);
    std::vector<unsigned char> bytes[13];D3D11_SUBRESOURCE_DATA initial[13]={};
    if(ok)for(UINT mip=0;mip<h.mips;++mip){
        const UINT row=MaterialRowBytes(h,mip);bytes[mip].resize(size_t(row)*MaterialRows(h,mip));
        if(!read(bytes[mip].data(),UINT(bytes[mip].size()))){ok=false;break;}
        initial[mip].pSysMem=bytes[mip].data();initial[mip].SysMemPitch=row;
    }
    unsigned char extra;DWORD count=0;
    if(ok)ok=ReadFile(file,&extra,1,&count,nullptr)&&count==0;
    const bool closed=CloseHandle(file)!=FALSE;if(!ok||!closed)return false;
    D3D11_TEXTURE2D_DESC td={};td.Width=h.width;td.Height=h.height;td.MipLevels=h.mips;td.ArraySize=1;
    td.Format=DXGI_FORMAT(h.format);td.SampleDesc.Count=1;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;td.Usage=D3D11_USAGE_IMMUTABLE;
    ComPtr<ID3D11Texture2D> texture;if(FAILED(device->CreateTexture2D(&td,initial,texture.GetAddressOf())))return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC vd={};vd.Format=DXGI_FORMAT(h.viewFormat);vd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
    vd.Texture2D.MostDetailedMip=h.firstMip;vd.Texture2D.MipLevels=h.viewMips;
    ComPtr<ID3D11ShaderResourceView> candidate;
    if(FAILED(device->CreateShaderResourceView(texture.Get(),&vd,candidate.GetAddressOf())))return false;
    out=candidate;return true;
}
}

#pragma once
#include "FilterTime.h"
#include <array>
#include <vector>

namespace NativeVisualReplay {
// Replaces only this filter's private albedo. No render surface, new draw,
// shader or context binding. All storage is allocated at initialization.
class FilterTimeTexture {
    std::array<std::vector<uint8_t>,11> pixels_;
    ComPtr<ID3D11Texture2D> texture_;
    ComPtr<ID3D11ShaderResourceView> view_;
    int last_=-2;
    static void Downsample(const std::vector<uint8_t>&src,std::vector<uint8_t>&dst,
        unsigned size,unsigned l,unsigned t,unsigned r,unsigned b) {
        for(unsigned y=t;y<b;++y)for(unsigned x=l;x<r;++x)for(unsigned c=0;c<4;++c){
            const unsigned p=((y*2)*(size*2)+x*2)*4+c;
            dst[(y*size+x)*4+c]=uint8_t((unsigned(src[p])+src[p+4]
                +src[p+size*8]+src[p+size*8+4]+2)/4);
        }
    }
public:
    HRESULT Load(ID3D11Device1*d,const wchar_t*root) {
        wchar_t path[MAX_PATH];if(swprintf_s(path,L"%s\\timer-albedo.rgba",root)<0)return E_INVALIDARG;
        pixels_[0].resize(FilterTime::Size*FilterTime::Size*4);
        FILE*f=nullptr;if(_wfopen_s(&f,path,L"rb")||!f)return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        const bool ok=fread(pixels_[0].data(),1,pixels_[0].size(),f)==pixels_[0].size()&&fgetc(f)==EOF;
        fclose(f);if(!ok)return E_INVALIDARG;
        FilterTime::Paint(pixels_[0].data(),-1);
        D3D11_SUBRESOURCE_DATA data[11]={};
        for(unsigned m=0;m<11;++m){const unsigned size=1024u>>m;
            if(m){pixels_[m].resize(size*size*4);Downsample(pixels_[m-1],pixels_[m],size,0,0,size,size);}
            data[m].pSysMem=pixels_[m].data();data[m].SysMemPitch=size*4;
        }
        D3D11_TEXTURE2D_DESC desc={};desc.Width=desc.Height=1024;desc.MipLevels=11;
        desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;
        desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        HRESULT hr=d->CreateTexture2D(&desc,data,texture_.GetAddressOf());if(FAILED(hr))return hr;
        return d->CreateShaderResourceView(texture_.Get(),nullptr,view_.GetAddressOf());
    }
    ID3D11ShaderResourceView* View()const{return view_.Get();}
    void Update(ID3D11DeviceContext1*c,int seconds) {
        if(!view_||seconds==last_)return;
        last_=seconds;FilterTime::Paint(pixels_[0].data(),seconds);
        unsigned l=FilterTime::Left,t=FilterTime::Top,r=l+FilterTime::Width,b=t+FilterTime::Height;
        for(unsigned m=0;m<11;++m){const unsigned size=1024u>>m;
            if(m)Downsample(pixels_[m-1],pixels_[m],size,l,t,r,b);
            const D3D11_BOX box={l,t,0,r,b,1};
            c->UpdateSubresource(texture_.Get(),m,&box,pixels_[m].data()+(t*size+l)*4,size*4,0);
            l/=2;t/=2;r=(r+1)/2;b=(b+1)/2;
        }
    }
};
}

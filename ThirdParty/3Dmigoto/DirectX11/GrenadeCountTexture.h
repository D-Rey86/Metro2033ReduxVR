#pragma once
#include "BodyThrowableDisplay.h"
#include <array>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <cstring>
#include <d3d11_1.h>
#include <wrl/client.h>

namespace NativeVisualReplay {
// Count ink in the original albedo, like FilterTimeTexture. No added surface,
// draw or shader. UV-to-sidewall mapping is prepared offline from exact meshes.
class GrenadeCountTexture {
    struct Pixel {unsigned index;unsigned short x,y;unsigned char original[3];};
    std::vector<Pixel> map_, packMap_;
    std::array<std::vector<unsigned char>,11> pixels_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view_;
    unsigned size_=0,levels_=0,left_=0,top_=0,right_=0,bottom_=0,last_=0;
    bool visible_=false, usePackMap_=false;
    static void Downsample(const std::vector<unsigned char>& src,std::vector<unsigned char>& dst,
        unsigned size,unsigned l,unsigned t,unsigned r,unsigned b){
        for(unsigned y=t;y<b;++y)for(unsigned x=l;x<r;++x)for(unsigned c=0;c<4;++c){
            const unsigned p=((y*2)*(size*2)+x*2)*4+c;
            dst[(y*size+x)*4+c]=static_cast<unsigned char>((unsigned(src[p])+src[p+4]+src[p+size*8]+src[p+size*8+4]+2)/4);
        }
    }
    bool ReadMap(FILE* file,std::vector<Pixel>& output){
        std::unique_ptr<FILE,decltype(&fclose)> handle(file,&fclose);
        unsigned header[4]={};bool good=fread(header,4,4,file)==4&&header[0]==0x31434E47
            &&(header[1]==512||header[1]==1024)&&header[2]==header[1]&&header[3]>0&&header[3]<=header[1]*header[1];
        if(!good||(size_&&header[1]!=size_))return false;
        if(!size_){size_=header[1];levels_=size_==1024?11:10;left_=top_=size_;}
        output.resize(header[3]);unsigned previous=~0u;
        for(auto& p:output){
            good=fread(&p.index,4,1,file)==1&&fread(&p.x,2,1,file)==1&&fread(&p.y,2,1,file)==1
                &&p.index<size_*size_&&p.x<96&&p.y<96&&(previous==~0u||p.index>previous);
            if(!good)break;previous=p.index;
            const unsigned x=p.index%size_,y=p.index/size_;
            left_=(std::min)(left_,x);right_=(std::max)(right_,x+1);top_=(std::min)(top_,y);bottom_=(std::max)(bottom_,y+1);
        }
        return good&&fgetc(file)==EOF;
    }
public:
    HRESULT Load(ID3D11Device1* device,const wchar_t* root)try{
        if(!device||!root)return E_INVALIDARG;
        wchar_t path[MAX_PATH];FILE* file=nullptr;
        if(swprintf_s(path,L"%s\\count-map.bin",root)<0||_wfopen_s(&file,path,L"rb")||!file
            ||!ReadMap(file,map_))return E_INVALIDARG;
        if(swprintf_s(path,L"%s\\count-map-backpack.bin",root)<0)return E_INVALIDARG;
        if(_wfopen_s(&file,path,L"rb")==0&&!ReadMap(file,packMap_))return E_INVALIDARG;
        if(swprintf_s(path,L"%s\\count-albedo.rgba",root)<0||_wfopen_s(&file,path,L"rb")||!file)return E_INVALIDARG;
        pixels_[0].resize(size_*size_*4);
        bool good=fread(pixels_[0].data(),1,pixels_[0].size(),file)==pixels_[0].size()&&fgetc(file)==EOF;
        fclose(file);if(!good)return E_INVALIDARG;
        for(auto* map:{&map_,&packMap_})
            for(auto& p:*map)memcpy(p.original,pixels_[0].data()+p.index*4,3);
        D3D11_SUBRESOURCE_DATA data[11]={};
        for(unsigned m=0;m<levels_;++m){const unsigned size=size_>>m;
            if(m){pixels_[m].resize(size*size*4);Downsample(pixels_[m-1],pixels_[m],size,0,0,size,size);}
            data[m].pSysMem=pixels_[m].data();data[m].SysMemPitch=size*4;
        }
        D3D11_TEXTURE2D_DESC desc={};desc.Width=desc.Height=size_;desc.MipLevels=levels_;desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        HRESULT hr=device->CreateTexture2D(&desc,data,texture_.GetAddressOf());if(FAILED(hr))return hr;
        return device->CreateShaderResourceView(texture_.Get(),nullptr,view_.GetAddressOf());
    }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}
    ID3D11ShaderResourceView* View()const{return view_.Get();}
    static void Ink(unsigned count,unsigned char (&ink)[96*96]){
        memset(ink,0,sizeof(ink));char digits[11];const unsigned n=BodyThrowableDisplay::CountText(count,digits);
        const unsigned columns=(std::min)(n,3u),rows=(n+columns-1)/columns;
        const float height=(std::min)(64.f,84.f/rows-3.f),width=(std::min)(height*.55f,84.f/columns-3.f);
        auto rect=[&](float x,float y,float w,float h){
            for(unsigned j=unsigned(y);j<unsigned(y+h)&&j<96;++j)
                for(unsigned i=unsigned(x);i<unsigned(x+w)&&i<96;++i)ink[j*96+i]=1;
        };
        static const unsigned masks[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        for(unsigned d=0;d<n;++d){
            const float x=(96-columns*(width+3)+3)/2+(d%columns)*(width+3);
            const float y=(96-rows*(height+3)+3)/2+(d/columns)*(height+3),t=(std::max)(1.f,width*.16f);
            const float r[7][4]={{x+t,y,width-2*t,t},{x+width-t,y+t,t,height/2-t},
                {x+width-t,y+height/2,t,height/2-t},{x+t,y+height-t,width-2*t,t},
                {x,y+height/2,t,height/2-t},{x,y+t,t,height/2-t},{x+t,y+height/2-t/2,width-2*t,t}};
            for(unsigned s=0;s<7;++s)if(masks[digits[d]-'0']&(1u<<s))rect(r[s][0],r[s][1],r[s][2],r[s][3]);
        }
    }
    void Update(ID3D11DeviceContext1* context,unsigned count,bool visible,bool onBackpack){
        const bool pack=onBackpack&&!packMap_.empty();
        if(!view_||(visible==visible_&&(!visible||(count==last_&&pack==usePackMap_))))return;
        if(visible_&&pack!=usePackMap_){
            for(const auto& p:(usePackMap_?packMap_:map_))memcpy(pixels_[0].data()+p.index*4,p.original,3);
        }
        usePackMap_=pack;
        visible_=visible;last_=count;unsigned char ink[96*96];if(visible)Ink(count,ink);
        for(const auto& p:(pack?packMap_:map_)){auto* dest=pixels_[0].data()+p.index*4;
            if(!visible)memcpy(dest,p.original,3);
            else {const bool lit=ink[p.y*96+p.x]!=0;dest[0]=lit?235:22;dest[1]=lit?224:27;dest[2]=lit?147:23;}
        }
        unsigned l=left_,t=top_,r=right_,b=bottom_;
        for(unsigned m=0;m<levels_;++m){const unsigned size=size_>>m;
            if(m)Downsample(pixels_[m-1],pixels_[m],size,l,t,r,b);
            const D3D11_BOX box={l,t,0,r,b,1};context->UpdateSubresource(texture_.Get(),m,&box,pixels_[m].data()+(t*size+l)*4,size*4,0);
            l/=2;t/=2;r=(r+1)/2;b=(b+1)/2;
        }
    }
};
}

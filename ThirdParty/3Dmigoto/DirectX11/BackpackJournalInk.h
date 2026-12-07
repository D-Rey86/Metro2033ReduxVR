#pragma once
#include "NativeBackpackObjective.h"
#include "DDSTextureLoader.h"
#include <d3d11_1.h>
#include <wrl/client.h>
#include <array>
#include <cstdio>
#include <cwchar>
#include <vector>

namespace NativeVisualReplay {
// The original paper is a reserved 512 texel tile in the journal's sole
// albedo. Repaint that tile only when the list of native objectives changes.
class BackpackJournalInk {
    static constexpr unsigned Size=512, Levels=10;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view_;
    std::vector<BYTE> paper_;
    std::array<std::vector<BYTE>,Levels> pixels_;
    HDC dc_=nullptr;
    HBITMAP bitmap_=nullptr;
    HGDIOBJ previous_=nullptr;
    BYTE* ink_=nullptr;
    NativeBackpackObjective::Page last_{};
    unsigned generation_=~0u;
    ULONGLONG nextRead_=0;

    static bool Equal(const NativeBackpackObjective::Page& a,const NativeBackpackObjective::Page& b){
        if(a.count!=b.count)return false;
        for(unsigned i=0;i<a.count;++i)
            if(a.rows[i].heading!=b.rows[i].heading || std::wcscmp(a.rows[i].text,b.rows[i].text))return false;
        return true;
    }

    int Layout(const NativeBackpackObjective::Page& page,int height,bool render){
        const HFONT body=CreateFontW(-height,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe Print");
        const HFONT heading=CreateFontW(-(height+5),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe Print");
        if(!body||!heading){
            if(body)DeleteObject(body);
            if(heading)DeleteObject(heading);
            return Size;
        }
        const auto original=GetCurrentObject(dc_,OBJ_FONT);
        int top=102;
        for(unsigned i=0;i<page.count;++i){
            const auto& row=page.rows[i];
            SelectObject(dc_,row.heading?heading:body);
            wchar_t text[NativeBackpackObjective::MaxCharacters];
            const auto length=std::wcslen(row.text);
            std::memcpy(text,row.text,(length+1)*sizeof(wchar_t));
            CharUpperBuffW(text,DWORD(length));
            if(row.heading&&i)top+=5;
            RECT line={80,top,402,442};
            constexpr UINT format=DT_WORDBREAK|DT_NOPREFIX;
            const int heightUsed=DrawTextW(dc_,text,int(length),&line,format|DT_CALCRECT);
            if(render){
                line.right=402;
                DrawTextW(dc_,text,int(length),&line,format);
            }
            top+=heightUsed+3;
        }
        SelectObject(dc_,original);
        DeleteObject(body);
        DeleteObject(heading);
        return top;
    }

    void Paint(ID3D11DeviceContext1* context,const NativeBackpackObjective::Page& page){
        if(!view_)return;
        auto& top=pixels_[0];
        std::memcpy(top.data(),paper_.data(),paper_.size());
        if(page.count){
            std::memset(ink_,255,Size*Size*4);
            int size=24;
            while(size>12&&Layout(page,size,false)>413)size-=2;
            Layout(page,size,true);
            GdiFlush();
            for(size_t i=0;i<top.size();i+=4){
                const unsigned shade=48+207*unsigned(ink_[i])/255;
                for(unsigned c=0;c<3;++c)
                    top[i+c]=BYTE((unsigned(top[i+c])*shade+127)/255);
            }
        }
        for(unsigned level=0;level<Levels;++level){
            const unsigned size=Size>>level;
            auto& dest=pixels_[level];
            if(level){
                const auto& source=pixels_[level-1];
                for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x)for(unsigned c=0;c<4;++c){
                    const unsigned from=(y*size*4+x*2)*4+c;
                    dest[(y*size+x)*4+c]=BYTE((unsigned(source[from])+source[from+4]
                        +source[from+size*8]+source[from+size*8+4]+2)/4);
                }
            }
            const D3D11_BOX tile={0,0,0,size,size,1};
            context->UpdateSubresource(texture_.Get(),level,&tile,dest.data(),size*4,0);
        }
    }
public:
    ~BackpackJournalInk(){
        if(previous_)SelectObject(dc_,previous_);
        if(bitmap_)DeleteObject(bitmap_);
        if(dc_)DeleteDC(dc_);
    }
    HRESULT Load(ID3D11Device1* device,const wchar_t* root)try{
        if(!device||!root)return E_INVALIDARG;
        wchar_t path[MAX_PATH];
        if(swprintf_s(path,L"%s\\paper.rgba",root)<0)return E_INVALIDARG;
        FILE* file=nullptr;
        if(_wfopen_s(&file,path,L"rb")||!file)return E_INVALIDARG;
        paper_.resize(Size*Size*4);
        const bool read=fread(paper_.data(),1,paper_.size(),file)==paper_.size()&&fgetc(file)==EOF;
        fclose(file);
        if(!read)return E_INVALIDARG;
        if(swprintf_s(path,L"%s\\albedo.dds",root)<0)return E_INVALIDARG;
        Microsoft::WRL::ComPtr<ID3D11Resource> resource;
        auto result=DirectX::CreateDDSTextureFromFileEx(device,path,0,D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE,
            0,0,DirectX::DDS_LOADER_DEFAULT,resource.GetAddressOf(),view_.GetAddressOf(),nullptr);
        if(FAILED(result))return result;
        if(FAILED(resource.As(&texture_)))return E_INVALIDARG;
        D3D11_TEXTURE2D_DESC desc;
        texture_->GetDesc(&desc);
        if(desc.Width!=2048||desc.Height!=2048||desc.MipLevels<Levels||desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM)
            return E_INVALIDARG;
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(info.bmiHeader);
        info.bmiHeader.biWidth=Size;
        info.bmiHeader.biHeight=-int(Size);
        info.bmiHeader.biPlanes=1;
        info.bmiHeader.biBitCount=32;
        dc_=CreateCompatibleDC(nullptr);
        void* bits=nullptr;
        if(!dc_)return E_FAIL;
        bitmap_=CreateDIBSection(dc_,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!bitmap_||!bits)return E_FAIL;
        ink_=static_cast<BYTE*>(bits);
        previous_=SelectObject(dc_,bitmap_);
        SetTextColor(dc_,RGB(0,0,0));
        SetBkMode(dc_,TRANSPARENT);
        for(unsigned level=0;level<Levels;++level){
            const auto size=Size>>level;
            pixels_[level].resize(size*size*4);
        }
        return S_OK;
    }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}

    ID3D11ShaderResourceView* View()const{return view_.Get();}
    void Update(ID3D11DeviceContext1* context,unsigned generation,bool held){
        if(!view_||!ink_)return;
        if(generation_!=generation){
            const NativeBackpackObjective::Page blank{};
            if(last_.count)Paint(context,blank);
            last_=blank;
            generation_=generation;
            nextRead_=0;
        }
        if(!held){
            nextRead_=0;
            return;
        }
        const auto now=GetTickCount64();
        if(now<nextRead_)return;
        nextRead_=now+125;
        NativeBackpackObjective::Page page{};
        if(!NativeBackpackObjective::Read(page)||Equal(page,last_))return;
        Paint(context,page);
        last_=page;
    }
};
}
